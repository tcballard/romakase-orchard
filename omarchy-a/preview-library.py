#!/usr/bin/env python3
"""Capture the compiled browser with upstream catalogue data. Requires PyYAML."""
from pathlib import Path
from tempfile import TemporaryDirectory
from xml.etree import ElementTree as ET
import argparse
import os
import subprocess
import yaml

root = Path(__file__).resolve().parents[1]


def catalogue(data):
    roms = data / "roms/romakase"
    shots = data / "media/romakase/screenshots"
    roms.mkdir(parents=True)
    shots.mkdir(parents=True)
    games = ET.Element("gameList")
    titles = []
    for source in ("games", "games-b2d"):
        for image in sorted((root / source).glob("*/screenshot.png")):
            game = image.parent
            if game.name == "TEMPLATE":
                continue
            meta = yaml.safe_load((game / "meta.yml").read_text())
            # Non-playable scanner fixtures live only in this temporary home.
            # Never install these or invoke a game engine.
            name = game.name + (".b2d" if meta.get("engine") == "b2d" else ".love")
            (roms / name).write_text("Screenshot fixture only\n")
            scene = game / "scene-1.png"
            (shots / (game.name + ".png")).symlink_to(scene if scene.is_file() else image)
            entry = ET.SubElement(games, "game")
            ET.SubElement(entry, "path").text = "./" + name
            for k in ("name", "genre", "players", "desc"):
                ET.SubElement(entry, k).text = str(meta.get(k, ""))
            titles.append(meta["name"])
    ET.ElementTree(games).write(roms / "gamelist.xml", encoding="utf-8")
    return sorted(titles, key=str.lower)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--app", type=Path, default=root / "out/romakase-a/romakase-a")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory() as temp:
        data = Path(temp)
        titles = catalogue(data)
        print(f"{len(titles)} preview entries")
        env = dict(os.environ, HOME=temp, ROMAKASE_USERDATA=temp, SDL_AUDIODRIVER="dummy",
                   SDL_VIDEODRIVER="offscreen", LIBGL_ALWAYS_SOFTWARE="1")
        env.pop("ROMAKASE_PROFILE", None)
        for title, mode in (("Neon Drift", "shelf"), ("Omarchy Dash", "shelf"),
                            ("Koi", "shelf"), ("Hyper Zero", "grid"), ("Cavern", "grid")):
            if title not in titles:
                continue
            env["ROMAKASE_LIBRARY"] = mode
            out = args.out / (mode + "-" + title.replace(" ", "-") + ".png")
            buttons = ",".join(["down"] * titles.index(title))
            subprocess.run([args.app.resolve(), "--touch", "--view", "gamelist", "--size", "2048x1536",
                            "--press", buttons, "--screenshot", out.resolve()], env=env, check=True)


if __name__ == "__main__":
    main()
