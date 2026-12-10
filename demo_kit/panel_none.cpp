// In a browser the web page shows the controls (see bridge.hpp), so there is no panel.

#include "panel.hpp"

namespace demo {
std::unique_ptr<Panel> Panel::create_for_opengl() { return nullptr; }

std::unique_ptr<Panel> Panel::create_for_renderer(SDL_Renderer *) { return nullptr; }
} // namespace demo
