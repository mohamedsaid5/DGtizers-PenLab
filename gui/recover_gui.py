"""Recover UI literals as data from the supplied original PenLab 18 packages.
Python 3 standard library only. No PE is loaded or executed.
"""
import argparse
import collections
import csv
import hashlib
import json
import re
import xml.etree.ElementTree as ET
from pathlib import Path


HERE = Path(__file__).resolve().parent
BUILD_LOCATIONS = {
    "6cd4b4fb3d26e89ad3af315c0823eea539dcfe0d5d4564b69ba3857767c87eee": 505664,
    "bb982db661a494af50454ac4443d81ff725cfd031273561123fbc712d2aeb21d": 184520,
}
APP_HASH = "76d7d541afdf23c49d845d9f80602cd518a5c7540d4946a78cfdb4473cd0f18f"
APP_SIZE = 611328
READONLY_START, READONLY_END = 359936, 418944
HAS_ARABIC = re.compile(r"[\u0600-\u06FF]").search
PARAMETERS = re.compile(r"%[0-9]+").findall


def require(test, message):
    if not test:
        raise ValueError(message)


def extract(package):
    outer = package.read_bytes()
    start = BUILD_LOCATIONS.get(hashlib.sha256(outer).hexdigest())
    require(start is not None, "Expected the known original PenLab 18 setup or portable release")
    app = outer[start:start + APP_SIZE]
    require(hashlib.sha256(app).hexdigest() == APP_HASH, "Embedded application hash mismatch")
    slots = json.loads((HERE / "slots.json").read_text(encoding="utf-8"))

    def read(offset):
        require(READONLY_START <= offset < READONLY_END, "Text offset outside data area")
        require(app[offset-1] == 0, f"Invalid string start {offset}")
        result = app[offset:app.index(b"\x00", offset, READONLY_END)].decode("utf-8")
        require(result and all(c.isprintable() or c == "\n" for c in result), "Not a UI literal")
        return result

    records = []
    per_context = {}
    for context, first, second in slots.pop("localizations"):
        if HAS_ARABIC(read(first)):
            first, second = second, first
        en, ar = read(first), read(second)
        require(not HAS_ARABIC(en) and HAS_ARABIC(ar), "Invalid language pair")
        require(sorted(PARAMETERS(en)) == sorted(PARAMETERS(ar)), f"Token mismatch for {en}")
        require((context, en) not in per_context, f"Duplicate UI pair {context}, {en}")
        per_context[context, en] = ar
        records.append(dict(context=context, en=en, ar=ar, offset_en=first, offset_ar=second))

    constants = {key: [{"offset": loc, "text": read(loc)} for loc in group] for key, group in slots.items()}
    names = [p for p in records if p["context"] == "TestNames"]
    hints = [p for p in records if p["context"] == "Instructions"]
    require(len(names) == len(hints) == 16, "Unexpected test list")
    task_list = [{"label": {k:a[k] for k in ("en","ar")}, "hint": {k:b[k] for k in ("en","ar")}}
                 for a,b in zip(names,hints)]
    all_offsets = {o for v in slots.values() for o in v}
    all_offsets.update(r[k] for r in records for k in ("offset_en", "offset_ar"))
    for segment in re.finditer(rb"[^\x00]+", app[READONLY_START:READONLY_END]):
        try:
            text = segment[0].decode("utf-8")
        except UnicodeDecodeError:
            continue
        if HAS_ARABIC(text) and all(c.isprintable() or c == "\n" for c in text):
            require(READONLY_START + segment.start() in all_offsets, "Unexpected unindexed Arabic text")
    return records, constants, task_list


def publish(folder, records, constants, tasks):
    folder.mkdir(parents=True, exist_ok=True)

    def write(name, value):
        (folder / name).write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    write("v18-labels.json", records)
    write("v18-constants.json", constants)
    write("v18-tests.json", tasks)
    for name, blocks in [("light", [0, 1]), ("dark", [2, 3])]:
        qss = "".join(constants["styleBlocks"][i]["text"] for i in blocks)
        (folder / f"v18-{name}.qss").write_bytes(qss.encode("utf-8"))
    with (folder / "v18-labels.csv").open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.DictWriter(f, fieldnames=list(records[0]))
        writer.writeheader()
        writer.writerows(records)
    root = ET.Element("TS", version="2.1", language="ar_EG", sourcelanguage="en")
    contexts = {}
    for row in records:
        context = row["context"]
        if context not in contexts:
            contexts[context] = ET.SubElement(root, "context")
            ET.SubElement(contexts[context], "name").text = context
        item = ET.SubElement(contexts[context], "message")
        ET.SubElement(item, "source").text = row["en"]
        ET.SubElement(item, "translation").text = row["ar"]
    if hasattr(ET, "indent"):
        ET.indent(root)
    ET.ElementTree(root).write(folder / "v18-ar.ts", encoding="utf-8", xml_declaration=True)
    verify = ET.parse(folder / "v18-ar.ts").getroot().findall("context/message")
    require(len(verify) == len(records), "Unexpected message count")
    original = collections.Counter((r["en"],r["ar"]) for r in records)
    parsed = collections.Counter((el.findtext("source"),el.findtext("translation")) for el in verify)
    require(parsed == original, "Qt translation round trip failed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("destination", type=Path, nargs="?", default=HERE / "data")
    args = parser.parse_args()
    rec, groups, tasks = extract(args.original)
    publish(args.destination, rec, groups, tasks)
    print(f"Verified {len(rec)} EN/AR pairs, {len(tasks)} tests, {len(groups['colors'])} color literals, {len(groups['styleBlocks'])} QSS fragments.")
