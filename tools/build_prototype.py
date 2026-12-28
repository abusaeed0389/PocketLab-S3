#!/usr/bin/env python3
"""Embeds tools/pocketlab.wasm and tools/meshes.json into web/site/simulator.html."""
import base64, json, pathlib, struct
root = pathlib.Path(__file__).resolve().parent.parent
data = json.loads((root/"tools/meshes.json").read_text())
data["mesh"] = {k: base64.b64encode(struct.pack(f"<{len(v)}h", *[round(x*100) for x in v])).decode() for k, v in data["mesh"].items()}
html = (root/"tools/prototype_template.html").read_text()
html = html.replace("__DATA__", json.dumps(data, separators=(",", ":")))
html = html.replace("__WASM__", base64.b64encode((root/"tools/pocketlab.wasm").read_bytes()).decode())
(root/"web/site/simulator.html").write_text(html)
print("web/site/simulator.html", len(html)//1024, "KB")
