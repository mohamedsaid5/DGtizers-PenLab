"""Generate a C++17 reference header from the recovered PenLab 18 text only.

The UTF-8 literals are recovered data. All C++ declarations, names, groupings and
lookup logic are new. No compiled application code is read or copied here.
"""
import argparse
import json
import string
from pathlib import Path


HERE = Path(__file__).resolve().parent
BANNER = """// Generated from recovered PenLab 18 text. This header is new C++17 source.
// Run python3 generate_header.py in the accompanying source directory.
// Strings preserve their original UTF-8 bytes including spaces and placeholders.
// Context names are editorial groupings, not the original translation contexts.
#pragma once
#include <array>
#include <cstddef>
#include <string_view>

namespace penlab18 {
using View = std::string_view;

struct Text {
    View en;
    View ar;
    constexpr View get(bool arabic) const noexcept { return arabic ? ar : en; }
};

struct Entry {
    View context;
    Text text;
    std::size_t enOffset;
    std::size_t arOffset;
};

struct Task {
    Text label;
    Text hint;
};

struct Literal {
    View group;
    View text;
    std::size_t offset;
};
"""
END = """
constexpr View lookup(View context, View english, bool arabic) noexcept {
    if (arabic) {
        for (const auto &entry : messages) {
            if (entry.context == context && entry.text.en == english)
                return entry.text.ar;
        }
    }
    return english;
}

static_assert(tasks.size() == 16, "All 16 original tests are expected.");
} // namespace penlab18
"""


def u8(text):
    """Make an ASCII-only source expressing the exact UTF-8 string with C++17 u8."""
    if not isinstance(text, str) or not text or "\0" in text:
        raise ValueError("The input is not a nonempty UI string")
    parts = []
    for char in text:
        if char in '"\\':
            parts.append("\\" + char)
        elif char in string.printable and char >= " ":
            parts.append(char)
        elif char == "\n":
            parts.append("\\n")
        elif 0xa0 <= ord(char) <= 0xffff:
            parts.append("\\u%04x" % ord(char))
        elif ord(char) > 0xffff:
            parts.append("\\U%08x" % ord(char))
        else:
            raise ValueError("Unexpected control character in input")
    return 'u8"' + ''.join(parts) + '"'


def generate(data):
    def rows(filename):
        return json.loads((data / filename).read_text(encoding="utf-8"))

    messages = rows("v18-labels.json")
    tasks = rows("v18-tests.json")
    groups = rows("v18-constants.json")
    literals = [(group, item) for group, items in groups.items() for item in items]
    if len(messages) != 314 or len(tasks) != 16:
        raise ValueError("Incomplete PenLab 18 localization data")
    index = {}
    output = [BANNER, "inline constexpr std::array<Entry, %d> messages{{" % len(messages)]
    for i, m in enumerate(messages):
        key = m["context"], m["en"]
        if key in index:
            raise ValueError("Duplicate context and source string")
        index[key] = i
        output.append("    {%s, {%s, %s}, %d, %d}," % (u8(m["context"]), u8(m["en"]), u8(m["ar"]),
                                                       m["offset_en"], m["offset_ar"]))
    output.extend(["}};", "", "inline constexpr std::array<Task, %d> tasks{{" % len(tasks)])
    for task in tasks:
        label = index["TestNames", task["label"]["en"]]
        hint = index["Instructions", task["hint"]["en"]]
        if messages[label]["ar"] != task["label"]["ar"] or messages[hint]["ar"] != task["hint"]["ar"]:
            raise ValueError("Recovered test text does not match localized labels")
        output.append("    {messages[%d].text, messages[%d].text}," % (label, hint))
    output.extend(["}};", "", "inline constexpr std::array<Literal, %d> literals{{" % len(literals)])
    for group, item in literals:
        output.append("    {%s, %s, %d}," % (u8(group), u8(item["text"]), item["offset"]))
    output.extend(["}};", END])
    return "\n".join(output).encode("ascii")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, default=HERE / "data")
    parser.add_argument("--output", type=Path, default=HERE / "penlab18_text.h")
    args = parser.parse_args()
    header = generate(args.data)
    args.output.write_bytes(header)
    print(f"Generated {args.output.name} ({len(header)} bytes)")
