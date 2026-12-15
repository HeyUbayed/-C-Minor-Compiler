"""Local-only API adapter. It delegates all language work to cminorcc."""
from __future__ import annotations
import base64, os, resource, shutil, signal, subprocess, tempfile
from pathlib import Path
from typing import Literal
from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_COMPILER = ROOT / "compiler" / "build" / "cminorcc"
COMPILER = Path(os.environ.get("CMINORCC", str(DEFAULT_COMPILER))).resolve()
MAX_SOURCE = 32 * 1024
COMPILE_TIMEOUT = 8
RUN_TIMEOUT = 2
app = FastAPI(title="C Minor Compiler API", version="1.0.0", docs_url="/api/docs")
app.add_middleware(CORSMiddleware, allow_origins=["http://127.0.0.1:5173", "http://localhost:5173"], allow_methods=["GET", "POST"], allow_headers=["*"])

class SourceRequest(BaseModel):
    source: str = Field(min_length=1, max_length=32768)
    filename: str = Field(default="main.cm", pattern=r"^[A-Za-z0-9_.-]+\.(cm|c)$")

class Result(BaseModel):
    ok: bool
    action: str
    exit_code: int
    stdout: str = ""
    stderr: str = ""
    artifacts: list[dict] = []
    execution_exit_status: int | None = None
    backend_available: bool | None = None


def compiler_ready() -> bool:
    return COMPILER.is_file() and os.access(COMPILER, os.X_OK)

def invoke(args: list[str], cwd: Path, timeout: int = COMPILE_TIMEOUT) -> tuple[int, str, str]:
    proc = None
    try:
        proc = subprocess.Popen(args, cwd=cwd, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                start_new_session=True, env={**os.environ, "PATH": os.environ.get("PATH", "")})
        out, err = proc.communicate(timeout=timeout)
        return proc.returncode, out, err
    except subprocess.TimeoutExpired:
        if proc is not None:
            try: os.killpg(proc.pid, signal.SIGKILL)
            except ProcessLookupError: pass
            out, err = proc.communicate()
        else: out, err = "", ""
        return 124, out, "TIMEOUT: compiler action exceeded its time limit\n" + err
    except OSError as e:
        return 127, "", f"IO_ERROR: unable to start compiler: {e}"

def write_source(req: SourceRequest, td: str) -> Path:
    if len(req.source.encode("utf-8")) > MAX_SOURCE:
        raise HTTPException(413, "Source exceeds the 32 KiB limit")
    p = Path(td) / req.filename
    p.write_text(req.source, encoding="utf-8", newline="")
    return p

def text_artifact(path: Path, name: str | None = None) -> dict:
    return {"name": name or path.name, "kind": "text", "content": path.read_text(errors="replace")}

def binary_artifact(path: Path, name: str | None = None) -> dict:
    return {"name": name or path.name, "kind": "binary", "content_base64": base64.b64encode(path.read_bytes()).decode("ascii"), "size": path.stat().st_size}

@app.get("/api/health")
def health():
    return {"api": "ok", "compiler_path": str(COMPILER), "compiler_available": compiler_ready(), "backend": "llvm", "backend_available": shutil.which("llc") is not None}

@app.get("/api/capabilities")
def capabilities():
    if not compiler_ready():
        return {"available": False, "message": "cminorcc executable is not built", "backend_available": shutil.which("llc") is not None}
    rc, out, err = invoke([str(COMPILER), "--capabilities"], ROOT)
    return {"available": rc == 0, "exit_code": rc, "text": out, "stderr": err, "backend_available": shutil.which("llc") is not None}

@app.post("/api/check", response_model=Result)
def check(req: SourceRequest):
    if not compiler_ready(): raise HTTPException(503, "Compiler executable is not built")
    with tempfile.TemporaryDirectory(prefix="cm-api-") as td:
        src = write_source(req, td)
        rc, out, err = invoke([str(COMPILER), "--check", str(src)], Path(td))
        return Result(ok=rc == 0, action="check", exit_code=rc, stdout=out, stderr=err)

STAGES = {"tokens": "--dump-tokens", "ast": "--dump-ast", "symbols": "--dump-symbols", "student-ir": "--dump-ir", "llvm-ir": "--emit-backend-ir"}
@app.post("/api/stage/{stage}", response_model=Result)
def stage(stage: str, req: SourceRequest):
    allowed = set(STAGES) | {"source", "semantic", "assembly", "object", "executable"}
    if stage not in allowed: raise HTTPException(404, "Unknown compiler stage")
    if not compiler_ready(): raise HTTPException(503, "Compiler executable is not built")
    with tempfile.TemporaryDirectory(prefix="cm-api-") as td:
        src = write_source(req, td)
        if stage == "source":
            return Result(ok=True, action="source", exit_code=0, artifacts=[text_artifact(src, req.filename)])
        if stage == "semantic":
            rc, out, err = invoke([str(COMPILER), "--check", str(src)], Path(td))
            return Result(ok=rc == 0, action=stage, exit_code=rc, stdout=out, stderr=err)
        if stage in STAGES:
            args = [str(COMPILER), STAGES[stage], str(src)]
            artifacts = []
            if stage == "llvm-ir":
                dest = Path(td) / (Path(req.filename).stem + ".ll")
                args += ["-o", str(dest)]
            rc, out, err = invoke(args, Path(td))
            if rc == 0 and stage == "llvm-ir" and dest.exists(): artifacts.append(text_artifact(dest))
            return Result(ok=rc == 0, action=stage, exit_code=rc, stdout=out, stderr=err, artifacts=artifacts)
        stem = Path(req.filename).stem
        asm, obj, exe = (Path(td) / f"{stem}.s", Path(td) / f"{stem}.o", Path(td) / stem)
        rc, out, err = invoke([str(COMPILER), str(src), "-o", str(asm)], Path(td))
        if rc != 0: return Result(ok=False, action=stage, exit_code=rc, stdout=out, stderr=err)
        if stage == "assembly": return Result(ok=True, action=stage, exit_code=0, artifacts=[text_artifact(asm)])
        try:
            a = subprocess.run(["gcc", "-c", str(asm), "-o", str(obj)], cwd=td, capture_output=True, text=True, timeout=5)
            if a.returncode: return Result(ok=False, action=stage, exit_code=a.returncode, stderr=a.stderr, artifacts=[text_artifact(asm)])
            if stage == "object": return Result(ok=True, action=stage, exit_code=0, artifacts=[text_artifact(asm), binary_artifact(obj)])
            l = subprocess.run(["gcc", "-no-pie", str(obj), "-o", str(exe)], cwd=td, capture_output=True, text=True, timeout=5)
            if l.returncode: return Result(ok=False, action=stage, exit_code=l.returncode, stderr=l.stderr, artifacts=[text_artifact(asm), binary_artifact(obj)])
            return Result(ok=True, action=stage, exit_code=0, artifacts=[text_artifact(asm), binary_artifact(obj), binary_artifact(exe)])
        except (OSError, subprocess.TimeoutExpired) as e:
            return Result(ok=False, action=stage, exit_code=1, stderr=f"TOOL_ERROR: {e}")

@app.post("/api/compile", response_model=Result)
def compile_source(req: SourceRequest):
    if not compiler_ready(): raise HTTPException(503, "Compiler executable is not built")
    with tempfile.TemporaryDirectory(prefix="cm-api-") as td:
        src = write_source(req, td); asm = Path(td) / (Path(req.filename).stem + ".s")
        rc, out, err = invoke([str(COMPILER), str(src), "-o", str(asm)], Path(td))
        artifacts = [text_artifact(asm)] if rc == 0 and asm.exists() else []
        return Result(ok=rc == 0, action="compile", exit_code=rc, stdout=out, stderr=err, artifacts=artifacts, backend_available=shutil.which("llc") is not None)

def limits():
    resource.setrlimit(resource.RLIMIT_CPU, (2, 2))
    resource.setrlimit(resource.RLIMIT_AS, (128 * 1024 * 1024, 128 * 1024 * 1024))
    resource.setrlimit(resource.RLIMIT_FSIZE, (2 * 1024 * 1024, 2 * 1024 * 1024))
    resource.setrlimit(resource.RLIMIT_NOFILE, (32, 32))
    resource.setrlimit(resource.RLIMIT_STACK, (8 * 1024 * 1024, 8 * 1024 * 1024))
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))

@app.post("/api/run", response_model=Result)
def run_source(req: SourceRequest):
    if not compiler_ready(): raise HTTPException(503, "Compiler executable is not built")
    with tempfile.TemporaryDirectory(prefix="cm-run-") as td:
        src = write_source(req, td); stem = Path(req.filename).stem
        asm, obj, exe = (Path(td) / f"{stem}.s", Path(td) / f"{stem}.o", Path(td) / stem)
        rc, out, err = invoke([str(COMPILER), str(src), "-o", str(asm)], Path(td))
        if rc != 0: return Result(ok=False, action="run", exit_code=rc, stdout=out, stderr=err, backend_available=shutil.which("llc") is not None)
        try:
            a = subprocess.run(["gcc", "-c", str(asm), "-o", str(obj)], cwd=td, capture_output=True, text=True, timeout=5)
            if a.returncode: return Result(ok=False, action="assemble", exit_code=a.returncode, stderr=a.stderr, artifacts=[text_artifact(asm)])
            l = subprocess.run(["gcc", "-no-pie", str(obj), "-o", str(exe)], cwd=td, capture_output=True, text=True, timeout=5)
            if l.returncode: return Result(ok=False, action="link", exit_code=l.returncode, stderr=l.stderr, artifacts=[text_artifact(asm), binary_artifact(obj)])
            try:
                p = subprocess.run([str(exe)], cwd=td, capture_output=True, text=True, timeout=RUN_TIMEOUT, preexec_fn=limits)
                artifacts = [text_artifact(asm), binary_artifact(obj), binary_artifact(exe)]
                return Result(ok=True, action="run", exit_code=0, stdout=p.stdout, stderr=p.stderr, artifacts=artifacts, execution_exit_status=p.returncode)
            except subprocess.TimeoutExpired:
                return Result(ok=False, action="run", exit_code=124, stderr="EXECUTION_TIMEOUT: program exceeded two seconds", artifacts=[text_artifact(asm), binary_artifact(obj)])
        except (OSError, subprocess.TimeoutExpired) as e:
            return Result(ok=False, action="run", exit_code=1, stderr=f"TOOL_ERROR: {e}")
