# Local Compiler API

The API is a thin adapter; it does not parse or compile C Minor itself. It invokes the C++ `cminorcc` executable with fixed argument arrays and uses temporary directories.

```bash
python3 -m venv .venv
. .venv/bin/activate
pip install -r api/requirements.txt
uvicorn api.app:app --host 127.0.0.1 --port 8000
```

Endpoints: `GET /api/health`, `GET /api/capabilities`, `POST /api/check`, `POST /api/stage/{tokens|ast|symbols|ir|backend-ir}`, `POST /api/compile`, and `POST /api/run`. POST bodies contain `source` and optional `filename`.

Keep this service bound to localhost. The run endpoint has short CPU, address-space, file-size and wall-clock limits, but it is a course demonstration adapter, not a hardened multi-tenant sandbox. Do not expose it to the public internet.
