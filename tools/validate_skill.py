#!/usr/bin/env python3
"""Checks the skill's header, its links and that nothing private slipped in. Needs only Python's standard library."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKILL = ROOT / "skills/nextui-development"
PRIVATE = {
    "private IP address": r"\b(?:192\.168|10\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}\b",
    "MAC address": r"\b(?:[0-9a-f]{2}:){5}[0-9a-f]{2}\b",
    "home folder": r"/(?:home|Users)/[a-z]\w+",
    "e-mail address": r"[\w.+-]+@[\w-]+\.(?:com|net|org|no)\b",
}


def anchors(path):
    text = re.sub(r"```.*?```", "", path.read_text(encoding="utf-8"), flags=re.DOTALL)
    return {re.sub(r"[^\w\- ]", "", h.lower()).replace(" ", "-") for h in re.findall(r"^#{1,6} +(.+?) *$", text, re.MULTILINE)}


def main():
    problems, links = [], 0
    head = re.match(r"\A---\n(.*?)\n---\n", (SKILL / "SKILL.md").read_text(encoding="utf-8"), re.DOTALL)
    fields = dict(line.split(": ", 1) for line in head[1].splitlines()) if head else {}
    if fields.get("name") != SKILL.name:
        problems.append("SKILL.md: name must be the folder's name")
    if not 1 <= len(fields.get("description", "")) <= 1024:
        problems.append("SKILL.md: description must be 1-1024 characters")
    if ": " in fields.get("description", ""):
        problems.append("SKILL.md: ': ' in the description breaks the YAML")
    for path in sorted(p for p in ROOT.rglob("*") if p.is_file() and ".git" not in p.relative_to(ROOT).parts):
        name = path.relative_to(ROOT)
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            problems.append(f"{name}: a binary file")
            continue
        problems += [f"{name}: {what}: {m[0]}" for what, rx in PRIVATE.items() for m in re.finditer(rx, text, re.IGNORECASE)]
        if path.suffix == ".json":
            json.loads(text)
        if path.suffix != ".md":
            continue
        for link in re.findall(r"\]\(([^)\s]+)\)", re.sub(r"```.*?```", "", text, flags=re.DOTALL)):
            if re.match(r"[a-z]+:", link):
                continue
            links += 1
            file, _, anchor = link.partition("#")
            target = (path.parent / file).resolve() if file else path
            if not target.exists():
                problems.append(f"{name}: no such file: {link}")
            elif anchor and anchor not in anchors(target):
                problems.append(f"{name}: no such heading: {link}")
            elif path.is_relative_to(SKILL) and not target.is_relative_to(SKILL):
                problems.append(f"{name}: links out of the skill: {link}")
    print("\n".join(problems) or f"OK: {links} local links")
    return bool(problems)


if __name__ == "__main__":
    sys.exit(main())
