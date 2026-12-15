# C Minor Compiler Studio

React + TypeScript + Vite interface. The editor, pipeline inspector, diagnostics, and artifact views call the local API; they do not implement or simulate compiler stages.

```bash
cd frontend
npm install
npm run dev
```

The API must be running at `http://127.0.0.1:8000`. The current editor uses Monaco's C/C++ syntax mode as a visual aid; it is not a claim of full C syntax support. Sample files are written in the C Minor baseline.
