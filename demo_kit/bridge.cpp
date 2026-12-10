#include "bridge.hpp"

#ifdef __EMSCRIPTEN__
# include <emscripten.h>

# include <cstddef>

namespace {
demo::Controls *attached_controls{};
} // namespace

// clang-format off
EM_JS(void, demo_js_describe, (const char *json), {
  if (Module.demo && Module.demo.describe) {
    Module.demo.describe(UTF8ToString(json));
  }
});

EM_JS(void, demo_js_state, (const char *json), {
  if (Module.demo && Module.demo.state) {
    Module.demo.state(UTF8ToString(json));
  }
});
// clang-format on

extern "C" {
EMSCRIPTEN_KEEPALIVE void demo_set(const int index, const double value) {
  if (attached_controls != nullptr && index >= 0) {
    attached_controls->set(static_cast<std::size_t>(index), value);
  }
}

EMSCRIPTEN_KEEPALIVE void demo_trigger(const int index) {
  if (attached_controls != nullptr && index >= 0) {
    attached_controls->trigger(static_cast<std::size_t>(index));
  }
}
}

namespace demo::bridge {
void attach(Controls *controls) { attached_controls = controls; }

void describe(const std::string &json) { demo_js_describe(json.c_str()); }

void state(const std::string &json) { demo_js_state(json.c_str()); }
} // namespace demo::bridge
#else
namespace demo::bridge {
void attach(Controls *) {}

void describe(const std::string &) {}

void state(const std::string &) {}
} // namespace demo::bridge
#endif
