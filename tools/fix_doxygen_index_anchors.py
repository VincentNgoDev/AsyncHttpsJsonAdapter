#!/usr/bin/env python3
"""Repair Doxygen-generated alphabetical quick-index anchors in function pages."""
from html import unescape
from pathlib import Path
import re
import sys

ITEM = re.compile(r'<li(?P<attrs>[^>]*)>(?P<body>.*?)</li>', re.S)
TAG = re.compile(r'<[^>]+>')

def main(root):
    for page in Path(root).glob("functions*.html"):
        source = page.read_text(encoding="utf-8")
        wanted = set(re.findall(r'href="#index_([a-z])"', source))
        for letter in wanted:
            if f'id="index_{letter}"' in source or f'name="index_{letter}"' in source:
                continue
            placed = [False]
            def add_anchor(match):
                if placed[0] or "searchBox" in match.group("attrs"):
                    return match.group(0)
                text = unescape(TAG.sub("", match.group("body"))).replace("\xa0", " ").strip()
                if text and text[0].lower() == letter:
                    placed[0] = True
                    return f'<li id="index_{letter}"{match.group("attrs")}>{match.group("body")}</li>'
                return match.group(0)
            source = ITEM.sub(add_anchor, source)
            if not placed[0]:
                raise SystemExit(f"No index entry {letter!r} found in {page}")
        page.write_text(source, encoding="utf-8", newline="\n")
    print("Doxygen alphabetical index anchors: normalized")

if __name__ == "__main__":
    if len(sys.argv) != 2: raise SystemExit("usage: fix_doxygen_index_anchors.py HTML_ROOT")
    main(sys.argv[1])
