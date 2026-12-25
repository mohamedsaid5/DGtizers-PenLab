#include "sensor.h"
#ifndef _WIN32
namespace sensor {
struct Engine::Impl {};
Engine::Engine() : p(new Impl) {
}
Engine::~Engine() = default;
void Engine::attach(void *) {
}
std::vector<Device> Engine::scan(Diagnostics *stats) {
    if (stats)
        *stats = {};
    return {};
}
void Engine::select(const std::wstring &, bool) {
}
void Engine::monitorPad(bool) {
}
std::vector<Event> Engine::events(void *) {
    return {};
}
} // namespace sensor
#else
#include "sensor_win.inc"
#endif
