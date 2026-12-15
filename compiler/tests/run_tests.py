#!/usr/bin/env python3
"""Deterministic source-level regression suite. Backend execution tests are separate."""
import os, subprocess, tempfile, time, shutil, re
from pathlib import Path
BIN = Path(__file__).resolve().parents[1] / "build" / "cminorcc"

def main():
    if not BIN.exists():
        raise SystemExit("Build first: make")
    P = [
      "int main(void){return 0;}",
      "int main(void){int x=4;return x;}",
      "int main(void){return 2+3*4==14?0:1;}".replace("?0:1", ""),
      "int main(void){int x=-(+5);if(x!=-5)return 1;return 0;}",
      "int main(void){if(3<4 && 4<=4 && 5>4 && 5>=5)return 0;return 1;}",
      "int main(void){if(2==2 && 2!=3)return 0;return 1;}",
      "int main(void){int x=0;x=x+3;return x-3;}",
      "int main(void){{int x=2;if(x!=2)return 1;}return 0;}",
      "int main(void){int x=1;{int x=2;if(x!=2)return 1;}if(x!=1)return 1;return 0;}",
      "int main(void){int i=0;while(i<3){i=i+1;}return i-3;}",
      "int main(void){int s=0;for(int i=0;i<4;i=i+1)s=s+i;return s-6;}",
      "int main(void){int i=0;while(1){i=i+1;break;}return i-1;}",
      "int main(void){int i=0;while(i<4){i=i+1;continue;}return i-4;}",
      "int main(void){if(1)return 0;return 1;}",
      "int main(void){if(0)return 1;else return 0;return 0;}",
      "int main(void){;return 0;}",
      "int add(int a,int b);int main(void){return add(2,3)-5;}int add(int a,int b){return a+b;}",
      "int fact(int n);int main(void){return fact(4)-24;}int fact(int n){if(n<=1)return 1;return n*fact(n-1);}",
      "int even(int n);int odd(int n);int main(void){if(even(8))return 0;return 1;}int even(int n){if(n==0)return 1;return odd(n-1);}int odd(int n){if(n==0)return 0;return even(n-1);}",
      "void noop(void){return;}int main(void){noop();return 0;}",
      "int id(int x){return x;}int main(void){return id(id(7))-7;}",
      "int sum(int a,int b,int c,int d,int e,int f){return a+b+c+d+e+f;}int main(void){return sum(1,2,3,4,5,6)-21;}",
      "int main(void){int x=0;if(0 && (x=1))return 1;return x;}",
      "int main(void){int x=0;if(1 || (x=1)){}return x;}",
      "int main(void){return 17%5-2;}",
      "int main(void){return (-7/3)+2;}",
      "int main(void){/* comment */ // line comment\nreturn 0;}",
      "int main(void){int/**/x=1;return x-1;}",
      "int main(void){int x=2;return x-2;}",
      "int main(void){int i=0;for(;i<2;)i=i+1;return i-2;}",
      "int main(void){int i=0;for(i=0;i<3;i=i+1){}return i-3;}",
      "int main(void){for(;;){break;}return 0;}",
      "int main(void){int i=0;for(i=0;i<5;i=i+1){if(i==2)continue;}return 0;}",
      "int main(void){if(1)return 0;else return 1;return 0;}",
      "void f(void){}int main(void){f();return 0;}",
      "int f(int);int f(int x){return x;}int main(void){return f(0);}",
      "int main(void){int x=1;x=1;return x-1;}",
      "int main(void){int x=1;int y=2;return (x+y)-3;}",
      "int main(void){return +0;}",
      "int zero(void){return 0;}int main(void){return zero();}",
      "int main(void){int x=0;{int y=2;x=x+y;}return x-2;}",
      "int main(void){int x=0;while(x<2){int y=x;x=x+1;}return x-2;}",
      "int main(void){int x=0;for(int i=0;i<2;i=i+1){x=x+1;}return x-2;}",
      "int main(void){int x=0;if((x=1)==1)return 0;return 1;}",
      "int main(void){int x=0;return (x=3)-3;}",
      "int main(void){return 1+2+3+4-10;}",
      "int main(void){return 20/5/2-2;}",
      "int main(void){return 1<2==1;}",
      "int main(void){return !!0;}",
      "int main(void){return 0;}\r\n",
      "int main(void){int x=1;int y=x+(x=2);if(y!=3)return 1;if(x!=2)return 1;return 0;}",
      "int pair(int a,int b){return a*10+b;}int main(void){int x=1;return pair(x,x=2)-12;}",
      "int main(void){int x=4;int y=(x=7);if(x!=7)return 1;if(y!=7)return 1;return 0;}",
      "int main(void){int a=0;int b=0;return (a=b=9)-9;}",
      "int main(void){if(1)if(0)return 1;else return 0;return 1;}",
      "int main(void){int i=0;int sum=0;while(i<3){int j=0;i=i+1;while(j<3){j=j+1;if(j==2)break;sum=sum+1;}}return sum-3;}",
      "int main(void){int sum=0;for(int i=0;i<5;i=i+1){if(i<3)continue;sum=sum+i;}return sum-7;}",
      "int f(int x){if(x<0)return -x;if(x==0)return 10;return x;}int main(void){return f(-3)+f(0)+f(2)-15;}",
      "int main(void){int x=1;return (x)=1?0:1;}".replace("?0:1", "-1"),
      "int main(void){int a=1;int b=2;return (a+b*3==7)-1;}",
      "void done(void);int main(void){done();return 0;}void done(void){return;}",
      "int identity(int);int main(void){return identity(6)-6;}int identity(int value){return value;}",
      "int main(void){int i=0;for(;i<4;)i=i+1;return i-4;}"
    ]
    N = [
      "#include <stdio.h>\nint main(void){return 0;}",
      "%:define X 1\nint main(void){return 0;}",
      "int main(void){/*\u00e9*/return 0;}",
      "int main(void){//\u00e9\nreturn 0;}",
      "int main(void){/*bare\rCR*/return 0;}",
      "float x;int main(void){return 0;}",
      "int main(void){int x=1;int x=2;return 0;}",
      "int main(void){return x;}",
      "int f(void);int main(void){return f();}",
      "int f(int x){return x;}int main(void){return f();}",
      "int main(void){return;} ",
      "void main(void){return;}",
      "int main(int x){return 0;}",
      "int main(void){break;return 0;}",
      "int main(void){continue;return 0;}",
      "int main(void){if(1)return 0;}",
      "int main(void){int x=1;return x++;}",
      "int main(void){return \"x\";}",
      "int main(void){return 'x';}",
      "int main(void){return 012;}",
      "int main(void){return 0x10;}",
      "int main(void){return 2147483648;}",
      "int main(void){return @;}",
      "int main(void){/* no end\nreturn 0;}",
      "int main(void){return (1+2;}",
      "int main(void){int x=1 return x;}",
      "int main(void){if(1) int x=2;return 0;}",
      "int f();int main(void){return 0;}",
      "int main(void){return later();}int later(void){return 0;}",
      "int f(void){return 0;}int main(void){f=2;return 0;}",
      "int main(void){return 0;}int main(void){return 0;}",
      "int main(void){int a=1;int b=2;return a+b;",
      "int main(void){return 1+;} ",
      "int main(void){int x[2];return 0;}",
      "int main(void){int *p;return 0;}",
      "int main(void){return foo(1);}",
      "int main(void){int x=1;return x(1);}",
      "void f(void){return 1;}int main(void){return 0;}",
      "int f(void){return 0;}int main(void){return f(1);}",
      "int main(void){return (void)0;}",
      "int main(void){return 0;}\\\n",
      "int main(void){return 0;}\n# define X 1\n",
      "int main(void){return 0;}\n%:define X 1\n",
      "int main(void){int x=1; x += 1; return 0;}",
      "int main(void){return 1<<2;}",
      "int main(void){return 1?2:3;}",
      "int main(void){return 1.0;}",
      "int main(void){return 1u;}",
      "int main(void){int x=1;return ++x;}",
      "int main(void){int x=1;return --x;}",
      "int main(void){int x=1;return x && ;}",
      "int main(void){return 0;} trailing",
      "int main(void){return 0_foo;}",
      "int f(int x){int x=1;return x;}int main(void){return 0;}",
      "int main(void){return 0;}\rint f(void){return 0;}",
      "int main(void){for(int i=0;i<1;i=i+1){}return i;}",
      "int main(void){int x=1;return 3=4;}",
      "void f(void){return;}int main(void){if(f())return 1;return 0;}",
      "int main(void){int f=0;return f();}",
      "int f(int x){return x;}int main(void){return f(1,2);}",
      "int f(int x,int x){return x;}int main(void){return 0;}",
      "int main(void){int x=1;}",
      "int main(void){int x=1;return 0;}int f(void){return 0;}int f(void){return 1;}",
      "int main(void){int x=0;return (x+1)=2;}",
      "int main(void){return 1;} void main2(void){return 1;}"
    ]
    total=0; failed=[]
    with tempfile.TemporaryDirectory(prefix="cminor-tests-") as td:
      for group, cases, expected in (("positive",P,0),("negative",N,1)):
        for i,src in enumerate(cases,1):
          p=Path(td)/f"{group}_{i}.cm";p.write_text(src,encoding="utf-8")
          try:r=subprocess.run([str(BIN),"--check",str(p)],capture_output=True,text=True,timeout=5)
          except subprocess.TimeoutExpired: failed.append(f"{group} {i}: timeout");continue
          total+=1
          if (r.returncode==0)!=(expected==0):failed.append(f"{group} {i}: expected {expected}, got {r.returncode}: {r.stderr.strip()}")
      # 100 deterministic malformed/mutated inputs, each with a strict five-second timeout.
      base="int main(void){int value=7;return value-7;}"
      mutations=[base[:k]+ch+base[k:] for k in range(1,len(base),max(1,len(base)//50)) for ch in ("@","?", "[", "\"", "\\")]
      mutations=(mutations+[base[:-i] for i in range(1,30)]+[base+";"*i for i in range(1,30)])[:100]
      if len(set(mutations)) != 100: failed.append(f"mutation corpus is not 100 distinct inputs ({len(set(mutations))})")
      for i,src in enumerate(mutations,1):
        p=Path(td)/f"mutated_{i}.cm";p.write_text(src,encoding="utf-8")
        try:r=subprocess.run([str(BIN),"--check",str(p)],capture_output=True,text=True,timeout=5)
        except subprocess.TimeoutExpired:failed.append(f"mutated {i}: timeout");continue
        total+=1
        if r.returncode==0:failed.append(f"mutated {i}: malformed input unexpectedly accepted")
      # Assert stable diagnostic categories and source locations for the principal error classes.
      diagnostic_cases = [
        ("preprocessing", "  #include <stdio.h>\nint main(void){return 0;}", "UNSUPPORTED_PREPROCESSING_DIRECTIVE", 1),
        ("line-splicing", "int main(void){\\\nreturn 0;}", "UNSUPPORTED_LINE_SPLICING", 1),
        ("lexical-comment", "int main(void){/*\u00e9*/return 0;}", "LEXICAL_ERROR", 1),
        ("syntax", "int main(void){return 0}", "SYNTAX_ERROR", 1),
        ("name", "int main(void){return missing;}", "NAME_ERROR", 1),
        ("type", "void f(void){return;}int main(void){return f();}", "TYPE_ERROR", 1),
        ("call", "int f(int x);int main(void){return f();}", "CALL_ERROR", 1),
        ("return", "int main(void){return;}", "RETURN_ERROR", 1),
        ("control-flow", "int main(void){break;return 0;}", "CONTROL_FLOW_ERROR", 1),
        ("unsupported-operator", "int main(void){int x=0;x++;return 0;}", "UNSUPPORTED_FEATURE", 1),
      ]
      for name,source,code,expected_rc in diagnostic_cases:
        p=Path(td)/f"diag_{name}.cm";p.write_text(source,encoding="utf-8")
        try:r=subprocess.run([str(BIN),"--check",str(p)],capture_output=True,text=True,timeout=5)
        except subprocess.TimeoutExpired:failed.append(f"diagnostic {name}: timeout");continue
        total+=1
        if r.returncode!=expected_rc or f"error [{code}]" not in r.stderr:
          failed.append(f"diagnostic {name}: expected exit {expected_rc} and {code}, got {r.returncode}: {r.stderr.strip()}")
        elif re.search(re.escape(str(p))+r":\d+:\d+:",r.stderr) is None:
          failed.append(f"diagnostic {name}: missing file path and 1-based line/column: {r.stderr.strip()}")
      missing=Path(td)/"missing-input.cm"
      try:r=subprocess.run([str(BIN),"--check",str(missing)],capture_output=True,text=True,timeout=5)
      except subprocess.TimeoutExpired:failed.append("diagnostic IO_ERROR: timeout")
      else:
        total+=1
        if r.returncode!=1 or "error [IO_ERROR]" not in r.stderr or str(missing)+":1:1:" not in r.stderr:
          failed.append(f"diagnostic IO_ERROR: missing stable file location: {r.stderr.strip()}")
      try:r=subprocess.run([str(BIN),"--unknown-option"],capture_output=True,text=True,timeout=5)
      except subprocess.TimeoutExpired:failed.append("diagnostic COMMAND_ERROR: timeout")
      else:
        total+=1
        if r.returncode!=2 or "COMMAND_ERROR" not in r.stderr:
          failed.append(f"diagnostic COMMAND_ERROR: expected exit 2, got {r.returncode}: {r.stderr.strip()}")
      related_cases = [
        ("duplicate-local", "int main(void){int x=1;int x=2;return 0;}", "NAME_ERROR"),
        ("incompatible-prototype", "int f(int x);int f(void);int main(void){return 0;}", "CALL_ERROR"),
      ]
      for name,source,code in related_cases:
        p=Path(td)/f"related_{name}.cm";p.write_text(source,encoding="utf-8")
        try:r=subprocess.run([str(BIN),"--check",str(p)],capture_output=True,text=True,timeout=5)
        except subprocess.TimeoutExpired:failed.append(f"related declaration {name}: timeout");continue
        total+=1
        if r.returncode!=1 or f"error [{code}]" not in r.stderr or "previous declaration at " not in r.stderr:
          failed.append(f"related declaration {name}: expected {code} with prior declaration location, got {r.returncode}: {r.stderr.strip()}")
      # Force a backend failure with a controlled fake llc and verify destination preservation.
      fake = Path(td) / "fake-bin"; fake.mkdir()
      llc = fake / "llc"; llc.write_text("#!/bin/sh\necho intentional-backend-failure >&2\nexit 7\n"); llc.chmod(0o755)
      src = Path(td) / "preserve.cm"; src.write_text("int main(void){return 0;}")
      dest = Path(td) / "existing.s"; dest.write_text("KEEP-OLD-ASSEMBLY\n")
      env = dict(os.environ); env["PATH"] = str(fake) + os.pathsep + env.get("PATH", "")
      try: r = subprocess.run([str(BIN), str(src), "-o", str(dest)], capture_output=True, text=True, timeout=5, env=env)
      except subprocess.TimeoutExpired: failed.append("output preservation: timeout")
      else:
        total += 1
        if r.returncode == 0 or dest.read_text() != "KEEP-OLD-ASSEMBLY\n": failed.append("output preservation: backend failure did not preserve destination")
        if "command:" not in r.stderr or "exit status: 7" not in r.stderr: failed.append("backend diagnostic: missing command arguments or exit status")
        if list(Path(td).glob("existing.s.tmp.*")): failed.append("backend cleanup: temporary files remain after backend failure")
      # Successful fake backend: verify LLVM's .prefalign is normalized to GNU as syntax.
      fake_ok = Path(td) / "fake tools with spaces"; fake_ok.mkdir()
      fake_asm = fake_ok / "llc"
      fake_asm.write_text("#!/bin/sh\nout=\nwhile [ \"$#\" -gt 0 ]; do if [ \"$1\" = \"-o\" ]; then shift; out=\"$1\"; fi; shift; done\ncat > \"$out\" <<'ASM'\n.text\n.addrsig\n.addrsig_sym main\n.prefalign 4, .Lfunc_end, nop\n.globl main\n.type main,@function\nmain:\n  xorl %eax, %eax\n  ret\n.Lfunc_end:\n.size main, .Lfunc_end-main\n.section .note.GNU-stack,\"\",@progbits\nASM\n", encoding="utf-8")
      fake_asm.chmod(0o755)
      fake_src = Path(td) / "gnu compat source.cm"; fake_src.write_text("int main(void){return 0;}")
      fake_out = Path(td) / "gnu compat output.s"; fake_obj = Path(td) / "gnu compat output.o"; fake_exe = Path(td) / "gnu compat output"
      env_ok = dict(os.environ); env_ok["PATH"] = str(fake_ok) + os.pathsep + env_ok.get("PATH", "")
      try: cr = subprocess.run([str(BIN), str(fake_src), "-o", str(fake_out)], capture_output=True, text=True, timeout=5, env=env_ok)
      except subprocess.TimeoutExpired: failed.append("GNU assembly compatibility: compiler timeout"); cr = None
      total += 1
      if cr is None or cr.returncode != 0:
        failed.append("GNU assembly compatibility: normalized compile failed" + (f": {cr.stderr.strip()}" if cr else ""))
      elif any(d in fake_out.read_text() for d in (".prefalign", ".addrsig")): failed.append("GNU assembly compatibility: LLVM-only directive remained in .s")
      elif shutil.which("as") and shutil.which("gcc"):
        ar = subprocess.run([shutil.which("as"), "--64", "-o", str(fake_obj), str(fake_out)], capture_output=True, text=True, timeout=5)
        lr = subprocess.run([shutil.which("gcc"), "-no-pie", str(fake_obj), "-o", str(fake_exe)], capture_output=True, text=True, timeout=5) if ar.returncode == 0 else None
        xr = subprocess.run([str(fake_exe)], capture_output=True, text=True, timeout=5) if lr and lr.returncode == 0 else None
        if ar.returncode != 0: failed.append("GNU assembly compatibility: GNU as rejected normalized assembly: " + ar.stderr.strip())
        elif lr is None or lr.returncode != 0: failed.append("GNU assembly compatibility: GCC link failed: " + (lr.stderr.strip() if lr else "assembler failed"))
        elif xr is None or xr.returncode != 0: failed.append("GNU assembly compatibility: executable did not exit 0")
      else: failed.append("GNU assembly compatibility: as or gcc is missing")
      # Stage dumps and backend IL must be reproducible for an unchanged input.
      reproducible = Path(td) / "reproducible.cm"
      reproducible.write_text("int twice(int x){return x*2;}int main(void){return twice(4)-8;}")
      for option in ("--dump-tokens", "--dump-ast", "--dump-symbols", "--dump-ir", "--emit-backend-ir"):
        first = subprocess.run([str(BIN), option, str(reproducible)], capture_output=True, text=True, timeout=5)
        second = subprocess.run([str(BIN), option, str(reproducible)], capture_output=True, text=True, timeout=5)
        total += 1
        if first.returncode != 0 or second.returncode != 0 or first.stdout != second.stdout:
          failed.append(f"reproducibility: {option} output differs or failed")
    print(f"Executed {total} checks: {len(P)} positive, {len(N)} negative, 100 malformed/mutated, stable diagnostic/category/location checks, output preservation, GNU assembly compatibility, and deterministic stage dumps.")
    if failed:
      print("FAILURES:");print("\n".join(failed));return 1
    print("All source-level tests passed.")
    return 0
if __name__=="__main__":raise SystemExit(main())
