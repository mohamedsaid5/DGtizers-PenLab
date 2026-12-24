// C++17 test fixture for the recovered UTF-8 data. No Qt or PenLab runtime required.
#include "penlab18_text.h"
#include <cstdio>
#include <string_view>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {
using namespace penlab18;
constexpr std::array<View, 16> original_order{{
    "Pressure & release", "Tilt & hover", "Buttons & eraser", "Jitter", "Free drawing",
    "Coverage", "Horizontal line", "Diagonal line", "Sample rate & gaps", "Device photo",
    "Keys & dials", "Parallax", "Multi-touch", "Palm rejection", "Stress test", "Pressure curve"
}};
static_assert(messages.size() == 314);
static_assert(tasks.front().label.en == "Pressure & release");
static_assert(tasks.back().hint.en == "Solid line is input. Dashed line previews smoothing without changing the reading.");
static_assert(lookup("Device", "Start test", true) == u8"\u0628\u062f\u0621 \u0627\u0644\u0641\u062d\u0635");
static_assert(lookup("NoSuchContext", "Start test", true) == "Start test");
static_assert(lookup("Device", "Start test", false) == "Start test");

void emit_view(View value) {
    std::fwrite(value.data(), 1, value.size(), stdout);
    std::fputc(0, stdout);
}
} // namespace

int main(int argc, char **argv) {
    using namespace penlab18;
    bool dump = argc == 2 && View(argv[1]) == "--dump";
#ifdef _WIN32
    if (dump && _setmode(_fileno(stdout), _O_BINARY) < 0) return 5;
#endif
    for (const auto &m : messages) {
        if (m.enOffset == m.arOffset || lookup(m.context, m.text.en, true) != m.text.ar) return 1;
        if (dump) {
            emit_view(m.context);
            emit_view(m.text.en);
            emit_view(m.text.ar);
        }
    }
    for (std::size_t i = 0; i < tasks.size(); ++i) {
        const auto &task = tasks[i];
        if (task.label.en != original_order[i] || task.label.get(true).empty() || task.hint.get(false).empty())
            return 2;
        if (dump) {
            emit_view(task.label.en);
            emit_view(task.label.ar);
            emit_view(task.hint.en);
            emit_view(task.hint.ar);
        }
    }
    for (const auto &item : literals) {
        if (item.text.empty() || item.offset == 0) return 3;
        if (dump) {
            emit_view(item.group);
            emit_view(item.text);
        }
    }
    if (!dump)
        std::printf("Verified %zu tasks, %zu string pairs and %zu literals.\n",
                    tasks.size(), messages.size(), literals.size());
    return std::ferror(stdout) ? 4 : 0;
}
