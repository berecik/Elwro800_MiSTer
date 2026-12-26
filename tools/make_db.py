#!/usr/bin/env python3
# make_db.py: makes db.json for the MiSTer Downloader from the newest file in releases/ and the two scripts.
# Run it after adding a release. The ID must never change. Never overwrite an old release: a new date is a new file.
import glob, hashlib, json, os, time

ID = "berecik/Elwro800_MiSTer"
URL = f"https://raw.githubusercontent.com/{ID}/main/"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def entry(path, **extra):
    data = open(os.path.join(ROOT, path), "rb").read()
    return {"hash": hashlib.md5(data).hexdigest(), "size": len(data), "url": URL + path, **extra}


core = os.path.basename(sorted(glob.glob(ROOT + "/releases/Elwro800_*.rbf"))[-1])
files = {"_Computer/" + core: entry("releases/" + core, tangle=["elwro800_core"])}
for script in ("get_elwro800_roms.sh", "elwro800_network.sh"):
    files["Scripts/" + script] = entry(script)
db = {
    "v": 1,
    "db_id": ID,
    "timestamp": int(time.time()),
    "files": files,
    "folders": {"_Computer": {}, "Scripts": {}, "games": {}, "games/Elwro800": {}},
}
with open(ROOT + "/db.json", "w") as f:
    f.write(json.dumps(db, indent=1) + "\n")
print(core)
