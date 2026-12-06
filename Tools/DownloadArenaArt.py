"""Download the CC0 sources used by the arena. Run with standard Python 3."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import json
import time
import urllib.request
from zipfile import ZipFile, is_zipfile

RAW = Path(__file__).resolve().parents[1] / "ThirdPartyAssets_Raw"
ROBOT = "https://raw.githubusercontent.com/mrdoob/three.js/r180/examples/models/gltf/RobotExpressive/"
ASSETS = {
    "blaster.zip": "https://kenney.nl/assets/blaster-kit",
    "station.zip": "https://kenney.nl/assets/space-station-kit",
    "Robot.glb": ROBOT + "RobotExpressive.glb",
    "Robot-License.md": ROBOT + "README.md",
}
for surface in ("concrete_floor_02", "metal_plate_02"):
    for channel in ("diff", "nor_dx", "arm"):
        name = f"{surface}_{channel}_1k.jpg"
        ASSETS[name] = f"https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/{surface}/{name}"


def fetch(item):
    name, url = item
    target = RAW / name
    if not target.exists() or (name.endswith(".zip") and not is_zipfile(target)):
        if url.startswith("https://kenney.nl/assets/"):
            asset_id = url.removeprefix("https://kenney.nl/").encode().hex()
            endpoint = f"https://kenney.nl/download-link/{asset_id}?t={int(time.time())}"
            with urllib.request.urlopen(urllib.request.Request(endpoint, headers={"Referer": url}), timeout=30) as link:
                url = json.load(link)["url"]
            url = urllib.parse.urljoin("https://kenney.nl/", url)
        request = urllib.request.Request(url, headers={"User-Agent": "FPSArenaDemo asset importer"})
        with urllib.request.urlopen(request, timeout=75) as response, target.with_name(name + ".part").open("wb") as output:
            shutil.copyfileobj(response, output)
        target.with_name(name + ".part").replace(target)
    if target.suffix == ".zip":
        with ZipFile(target) as pack:
            pack.extractall(RAW / target.stem)
    print(name, target.stat().st_size, flush=True)


if __name__ == "__main__":
    RAW.mkdir(exist_ok=True)
    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(fetch, ASSETS.items()))
