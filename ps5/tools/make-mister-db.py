#!/usr/bin/env python3
# PSGopher - ps5/gamedata/mister-n64.tsv from MiSTer's N64 ROM database (github.com/MiSTer-devel/N64_ROM_Database,
# GPL-3.0; see NOTICE): its rules with their save-memory and accessory tags only. Its comments, which name the
# games, are left out (PSGopher names games by cartridge ID only).
#
#   ps5/tools/make-mister-db.py            fetch the database at the pin into .deps/src and write the file
#   ps5/tools/make-mister-db.py --check    the file is what the pinned database gives
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
import os
import re
import subprocess
import sys

REPO = "https://github.com/MiSTer-devel/N64_ROM_Database"
PIN = "ac5b7bc"  # (check-sources.sh compares it with upstream)
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, ".deps", "src", "mister-n64-db")
OUT = os.path.join(ROOT, "ps5", "gamedata", "mister-n64.tsv")
KEEP = ["eeprom512", "eeprom2k", "sram32k", "sram96k", "flash128k", "cpak", "rpak", "tpak", "rtc"]


def fetch():
    if not os.path.isdir(os.path.join(SRC, ".git")):
        subprocess.run(["git", "clone", "-q", REPO, SRC], check=True)
    subprocess.run(["git", "-C", SRC, "fetch", "-q", "origin"], check=True)
    subprocess.run(["git", "-C", SRC, "checkout", "-q", PIN], check=True)


def make():
    rev = subprocess.run(["git", "-C", SRC, "rev-parse", "--short=12", "HEAD"], check=True, capture_output=True,
                         text=True).stdout.strip()
    rules = []
    for line in open(os.path.join(SRC, "N64-database.txt"), encoding="utf-8"):
        line = line.split("#", 1)[0].strip()
        if not line or line.startswith(";"):
            continue
        key, _, tags = line.partition(" ")
        if re.fullmatch(r"[0-9a-fA-F]{32}", key):
            key = key.lower()
        elif re.fullmatch(r"ID:[A-Z0-9_]{4}[0-9A-F_]{2}", key):
            key = key[3:]
        else:
            raise SystemExit(f"make-mister-db: a rule this script does not know: {line!r}")
        kept = [t for t in tags.strip().split("|") if t in KEEP]
        rules.append(f"{key}\t{'|'.join(kept) if kept else '-'}")
    head = [
        "# PSGopher - MiSTer's N64 ROM database (github.com/MiSTer-devel/N64_ROM_Database at " + rev + ", GPL-3.0;",
        "# see NOTICE), made by ps5/tools/make-mister-db.py: its rules' save-memory and accessory tags, its comments left out.",
        "# key: the MD5 of the whole ROM (big-endian), or a header ID (category, game, destination: the header's",
        "#      0x3B-0x3E) and revision (0x3F, two hexadecimal digits), '_' matching anything",
        "# tags: eeprom512 eeprom2k sram32k sram96k flash128k (save memory), cpak rpak tpak (paks), rtc; '-' none",
    ]
    return "\n".join(head + rules) + "\n"


if __name__ == "__main__":
    if "--check" in sys.argv:
        # (the checkout at the pin, without the network: the host tests run it)
        have = subprocess.run(["git", "-C", SRC, "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
        if not have.startswith(PIN):
            print("make-mister-db: --check skipped (no checkout of the database at the pin: run the script once)")
            sys.exit(0)
    else:
        fetch()
    text = make()
    if "--check" in sys.argv:
        if open(OUT, encoding="utf-8").read() != text:
            raise SystemExit("make-mister-db: ps5/gamedata/mister-n64.tsv is not what the pinned database gives")
        print("make-mister-db: ps5/gamedata/mister-n64.tsv is the pinned database's")
    else:
        open(OUT, "w", encoding="utf-8").write(text)
        print(f"make-mister-db: {text.count(chr(10)) - 5} rules -> {OUT}")
