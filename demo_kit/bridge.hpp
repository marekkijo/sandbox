#pragma once

#include "controls.hpp"

#include <string>

namespace demo::bridge {
/**
 * @brief The link between a demo running in a browser and the web page around it.
 *
 * The page gets the description of the controls once (`Module.demo.describe(json)`) and their values whenever they
 * change (`Module.demo.state(json)`), and builds its own panel from them. It changes a control by calling the exported
 * `_demo_set(index, value)` or `_demo_trigger(index)`. Outside of a browser all of this does nothing.
 */
void attach(Controls *controls);
void describe(const std::string &json);
void state(const std::string &json);
} // namespace demo::bridge
