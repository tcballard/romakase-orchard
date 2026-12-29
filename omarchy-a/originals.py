#!/usr/bin/env python3
"""Build and stage the 26 Originals. Offline apart from explicit --fetch-demos."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess as sp
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PACK = runpy.run_path(str(ROOT / "scripts/pack-games.py"))
UPSTREAM = "5a7453543dbba9cd47870da3cc7a39c4677ee74e"
B2D = "e0bce54a0f3de38d00f0029de38b92c3c85b6525"
BLOOD = "0d07ddcf89721ce27cff19f8a346029fc0f28937"


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def compile_game(game, out, args):
    # Use a local Blood workspace. No compiler-time network or /usr overlay.
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        for name in ("native", "src", "vendor"):
            shutil.copytree(args.b2d / name, work / name)
        shutil.copytree(args.blood / "pkg/image", work / "image")
        shutil.copytree(game / "src", work / "game/src")
        shutil.copytree(game.parent / "shared/src", work / "rk/src")
        (work / "workspace.blood").write_text('Workspace { members: [".","rk","game","image"] }\n')
        image = work / "image/package.blood"
        image.write_text(re.sub(r"^ +test_deps:.*\n", "", image.read_text(), flags=re.M))
        package = (args.b2d / "package.blood").read_text()
        (work / "package.blood").write_text(package.replace("source: .Blood, ", "")
                                           .replace(', "-I/usr/include/freetype2"', ""))
        (work / "rk/package.blood").write_text("""Package {
    name: "rk"
    src: "src"
    caps: [.Env]
    deps: [Dep { name: "b2d", allow_ffi: true, caps: [] }]
}
""")
        (work / "game/package.blood").write_text("""Package {
    name: "game"
    src: "src"
    entry: "game.main"
    caps: [.Env]
    deps: [
        Dep { name: "b2d", allow_ffi: true, caps: [] }
        Dep { name: "rk", allow_ffi: true, caps: [.Env] }
    ]
}
""")
        sp.run(["blood", "pkg", "lock"], cwd=work, check=True)
        target = "linux-arm64" if args.arch == "aarch64" else "linux-x64"
        sp.run(["blood", "build", "game.main", "--target", target, "--release", "-o", "game-elf"],
               cwd=work, env=dict(os.environ, BLOOD_CPU="generic"), check=True)
        sp.run(["python3", game.parent / "tools/pack.py", work / "game-elf", game / "data", out], check=True)


def love(game, out):
    # Use upstream's inclusion rules and fix ZIP timestamps for repeat builds.
    from io import BytesIO
    data = PACK["pack_love_dir"](game, compressed=False)
    with zipfile.ZipFile(BytesIO(data)) as src, zipfile.ZipFile(out, "w") as dest:
        check("main.lua" in src.namelist(), f"Missing main.lua in {game}")
        for name in src.namelist():
            dest.writestr(zipfile.ZipInfo(name), src.read(name))


def elf(file, arch):
    with file.open("rb") as f:
        h = f.read(20)
    machine = {"aarch64": 183, "x86_64": 62}[arch]
    check(h[:6] == b"\x7fELF\x02\x01" and int.from_bytes(h[18:20], "little") == machine,
          f"Wrong architecture or invalid executable: {file}")


def runtime(root, out, notices):
    dest = out / "runtime"
    dest.mkdir()
    for name, pkg in [("love", "love"), ("libmodplug.so.1", "libmodplug1"),
                      ("libtheoradec.so.1", "libtheoradec1"), ("libluajit-5.1.so.2", "libluajit-5.1-2")]:
        src = "bin/love-11.5" if name == "love" else "lib/aarch64-linux-gnu/" + name
        elf(root / "usr" / src, "aarch64")
        shutil.copy(root / "usr" / src, dest / name)
        shutil.copyfile(root / "usr/share/doc" / pkg / "copyright", notices / (pkg + ".txt"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("b2d", "blood", "programs", "out"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--arch", choices=["aarch64", "x86_64"], default="aarch64")
    parser.add_argument("--love-sysroot", type=Path)
    parser.add_argument("--fetch-demos", action="store_true")
    parser.add_argument("--compile", action="store_true", help="Rebuild the ten games under games-b2d/")
    args = parser.parse_args()
    for folder, sha in [(args.b2d, B2D), (args.blood, BLOOD)]:
        head = sp.check_output(["git", "-C", folder, "rev-parse", "HEAD"], text=True).strip()
        check(head == sha, f"Expected {sha} in {folder}")
        sp.run(["git", "-C", folder, "diff", "--quiet", "HEAD"], check=True)
    # Read, never source, the upstream PKGBUILD at the pinned release.
    recipe = sp.check_output(["git", "-C", ROOT, "show", UPSTREAM + ":packages/romakase-games/PKGBUILD"], text=True)
    section = recipe.split("sha256sums_" + args.arch + "=(")[1].split(")")[0]
    hashes = {name: sha for sha, name in re.findall(r"'([0-9a-f]{64})'  # ([a-z-]+)", section)}
    check(len(hashes) == 10 and "_b2d=0.9.0" in recipe, "Review upstream release hashes")
    args.programs.mkdir(parents=True, exist_ok=True)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    check(not args.out.exists(), "Use a new output directory")
    games = PACK["discover_games"](ROOT / "games") + sorted(p.parent for p in (ROOT / "games-b2d").glob("*/meta.yml"))
    check(len(games) == len({g.name for g in games}) == 26, "Review the new game list")
    guide = dict(line.split("\t", 1) for line in (ROOT / "omarchy-a/controls.tsv").read_text().splitlines())
    check(guide.keys() == {g.name for g in games}, "Review touch guides")
    with tempfile.TemporaryDirectory(dir=args.out.parent) as temp:
        out = Path(temp) / "originals"
        roms = out / "romakase"
        shots = roms / "screenshots"
        shots.mkdir(parents=True)
        shutil.copyfile(ROOT / "omarchy-a/controls.tsv", out / "controls.tsv")
        notices = out / "notices"
        notices.mkdir()
        for folder, files in [(args.blood, ["LICENSE", "THIRD-PARTY-NOTICES.md", "UNICODE-LICENSE.txt"]),
                              (args.b2d, ["LICENSE", "NOTICE"])]:
            for f in files:
                shutil.copyfile(folder / f, notices / (("blood-" if folder == args.blood else "b2d-") + f))
        sources = ROOT / "games-b2d"
        for f in [*sources.rglob("*LICENSE*"), *sources.glob("*/sounds.txt")]:
            shutil.copyfile(f, notices / "-".join(f.relative_to(sources).parts))
        entries = []
        for game in games:
            slug = game.name
            meta = PACK["load_meta"](game)
            ext = ".b2d" if PACK["is_b2d"](meta) else ".love"
            binary = roms / (slug + ext)
            if ext == ".love":
                love(game, binary)
            else:
                src = args.programs / binary.name
                if game.parent == sources:
                    if args.compile:
                        compile_game(game, src, args)
                    check(src.read_bytes()[-8:] == b"B2DPACK1", f"Missing packed data in {src}")
                else:
                    if not src.exists() and args.fetch_demos:
                        url = f"https://github.com/bjarneo/b2d/releases/download/v0.9.0/{slug}-{args.arch}.b2d"
                        sp.run(["curl", "-fsSL", "--proto", "=https", "--proto-redir", "=https",
                                "--retry", "2", url, "-o", src], check=True)
                    check(hashlib.sha256(src.read_bytes()).hexdigest() == hashes[slug], f"Bad SHA-256 for {src}")
                elf(src, args.arch)
                shutil.copyfile(src, binary)
                binary.chmod(0o755)
            scene = game / "scene-1.png"
            shutil.copyfile(scene if scene.exists() else game / "screenshot.png", shots / (slug + ".png"))
            entries.append((slug, ext, meta))
        PACK["write_gamelist"](entries, roms / "gamelist.xml")
        if args.love_sysroot:
            check(args.arch == "aarch64", "Bundled runtime is ARM64 only")
            runtime(args.love_sysroot, out, notices)
        out.rename(args.out)
    print("Staged 26 games and artwork at", args.out)


if __name__ == "__main__":
    main()
