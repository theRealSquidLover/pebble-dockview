# SPDX-FileCopyrightText: 2026 theRealSquidLover
# SPDX-License-Identifier: GPL-3.0-only

"""Reject incomplete SDK bundles before uploading an installable artifact."""

import json
import re
from pathlib import Path
from zipfile import ZipFile

version = json.loads(Path("package.json").read_text())["version"]
if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
    raise SystemExit("Expected a numeric major.minor.patch version")
bundles = list(Path("build").glob("*.pbw"))
if len(bundles) != 1:
    raise SystemExit(f"Expected one PBW, found {bundles}")
bundle = bundles[0]
with ZipFile(bundle) as pbw:
    bad = pbw.testzip()
    if bad:
        raise SystemExit(f"Bad CRC for {bad}")
    for target in ("emery", "gabbro"):
        for member in ("manifest.json", "pebble-app.bin", "pebble-worker.bin", "app_resources.pbpack"):
            name = f"{target}/{member}"
            if name not in pbw.namelist() or not pbw.getinfo(name).file_size:
                raise SystemExit(f"Missing or empty {name}: {pbw.namelist()}")
    if not any(n.endswith("pebble-js-app.js") and pbw.getinfo(n).file_size for n in pbw.namelist()):
        raise SystemExit("Missing phone companion")
    for name in ("LICENSE", "NOTICE.md", "LICENSES/Apache-2.0.txt",
                 "resources/fonts/Inconsolata-LICENSE.txt", "resources/fonts/NotoSerif-LICENSE.txt"):
        if name not in pbw.namelist() or pbw.read(name) != Path(name).read_bytes():
            raise SystemExit(f"Missing or outdated {name}")
output = Path("dist") / f"DockView-{version}.pbw"
output.parent.mkdir(exist_ok=True)
bundle.replace(output)
print(f"file={output}")
