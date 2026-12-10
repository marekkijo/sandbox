// The panel of the desktop build, drawn with Dear ImGui. Not built for a browser: there the web page shows the
// controls (see bridge.hpp).

#include "panel.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cfloat>
#include <optional>
#include <string>
#include <vector>

namespace demo {
namespace {
constexpr auto panel_width = 300.0f;
constexpr auto panel_margin = 12.0f;
constexpr auto font_size = 15.0f;
constexpr auto title_font_size = 19.0f;

/** The name of a key as the font of the panel can show it: the font has no arrows. */
std::string key_text(const Key key) {
  switch (key) {
  case Key::Left:
    return "Left";
  case Key::Right:
    return "Right";
  case Key::Up:
    return "Up";
  case Key::Down:
    return "Down";
  default:
    return key_label(key);
  }
}

const auto accent = ImVec4{0.486f, 0.718f, 1.0f, 1.0f}; // #7cb7ff
const auto muted = ImVec4{0.64f, 0.66f, 0.70f, 1.0f};

std::optional<ImGuiKey> to_imgui_key(const Key key) {
  switch (key) {
  case Key::Backspace:
    return ImGuiKey_Backspace;
  case Key::Delete:
    return ImGuiKey_Delete;
  case Key::Return:
  case Key::NumericKeypadEnter:
    return ImGuiKey_Enter;
  case Key::Escape:
    return ImGuiKey_Escape;
  case Key::Left:
    return ImGuiKey_LeftArrow;
  case Key::Right:
    return ImGuiKey_RightArrow;
  case Key::Home:
    return ImGuiKey_Home;
  case Key::End:
    return ImGuiKey_End;
  case Key::LeftCtrl:
    return ImGuiMod_Ctrl;
  case Key::LeftGui:
    return ImGuiMod_Super;
  default:
    return std::nullopt;
  }
}

void apply_style() {
  ImGui::StyleColorsDark();
  auto &style = ImGui::GetStyle();
  style.WindowRounding = 10.0f;
  style.WindowBorderSize = 1.0f;
  style.WindowPadding = ImVec2{14.0f, 12.0f};
  style.FrameRounding = 6.0f;
  style.GrabRounding = 6.0f;
  style.PopupRounding = 6.0f;
  style.FramePadding = ImVec2{8.0f, 5.0f};
  style.ItemSpacing = ImVec2{8.0f, 7.0f};
  style.GrabMinSize = 14.0f;
  auto *colors = style.Colors;
  colors[ImGuiCol_WindowBg] = ImVec4{0.059f, 0.067f, 0.082f, 0.92f}; // #0f1115
  colors[ImGuiCol_PopupBg] = ImVec4{0.09f, 0.10f, 0.12f, 0.98f};
  colors[ImGuiCol_Border] = ImVec4{1.0f, 1.0f, 1.0f, 0.10f};
  colors[ImGuiCol_Text] = ImVec4{0.91f, 0.90f, 0.89f, 1.0f};
  colors[ImGuiCol_FrameBg] = ImVec4{1.0f, 1.0f, 1.0f, 0.07f};
  colors[ImGuiCol_FrameBgHovered] = ImVec4{1.0f, 1.0f, 1.0f, 0.11f};
  colors[ImGuiCol_FrameBgActive] = ImVec4{1.0f, 1.0f, 1.0f, 0.15f};
  colors[ImGuiCol_Button] = ImVec4{1.0f, 1.0f, 1.0f, 0.07f};
  colors[ImGuiCol_ButtonHovered] = ImVec4{accent.x, accent.y, accent.z, 0.30f};
  colors[ImGuiCol_ButtonActive] = ImVec4{accent.x, accent.y, accent.z, 0.50f};
  colors[ImGuiCol_Header] = ImVec4{accent.x, accent.y, accent.z, 0.25f};
  colors[ImGuiCol_HeaderHovered] = ImVec4{accent.x, accent.y, accent.z, 0.35f};
  colors[ImGuiCol_HeaderActive] = ImVec4{accent.x, accent.y, accent.z, 0.50f};
  colors[ImGuiCol_SliderGrab] = accent;
  colors[ImGuiCol_SliderGrabActive] = ImVec4{0.70f, 0.84f, 1.0f, 1.0f};
  colors[ImGuiCol_CheckMark] = accent;
  colors[ImGuiCol_Separator] = ImVec4{1.0f, 1.0f, 1.0f, 0.10f};
  colors[ImGuiCol_NavCursor] = ImVec4{0.0f, 0.0f, 0.0f, 0.0f};
}

// A small rounded box with the name of a key, at the right edge of the current line.
void draw_keys(const Control &control) {
  auto labels = std::vector<std::string>{};
  for (const auto key : {control.first_key(), control.second_key()}) {
    if (auto label = key_text(key); !label.empty()) {
      labels.push_back(std::move(label));
    }
  }
  if (labels.empty()) {
    return;
  }
  constexpr auto padding = 6.0f;
  constexpr auto gap = 4.0f;
  auto total = 0.0f;
  for (const auto &label : labels) {
    total += ImGui::CalcTextSize(label.c_str()).x + 2.0f * padding + gap;
  }
  ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - total + gap);
  auto *draw_list = ImGui::GetWindowDrawList();
  const auto height = ImGui::GetTextLineHeight() + 4.0f;
  for (const auto &label : labels) {
    const auto size = ImGui::CalcTextSize(label.c_str());
    const auto min = ImGui::GetCursorScreenPos();
    const auto max = ImVec2{min.x + size.x + 2.0f * padding, min.y + height};
    draw_list->AddRectFilled(min, max, IM_COL32(255, 255, 255, 22), 4.0f);
    draw_list->AddRect(min, max, IM_COL32(255, 255, 255, 50), 4.0f);
    draw_list->AddText(ImVec2{min.x + padding, min.y + 2.0f}, ImGui::GetColorU32(muted), label.c_str());
    ImGui::Dummy(ImVec2{size.x + 2.0f * padding, height});
    ImGui::SameLine(0.0f, gap);
  }
  ImGui::NewLine();
}

std::string pointer_text(const PointerHelp &help) {
  switch (help.input) {
  case PointerInput::Drag:
    return "Drag";
  case PointerInput::DragSecondary:
    return "Right button drag";
  case PointerInput::DragBoth:
    return "Both buttons drag";
  case PointerInput::Zoom:
    return "Wheel";
  case PointerInput::Tap:
    return "Click";
  case PointerInput::Keys: {
    auto text = std::string{};
    for (const auto key : help.keys) {
      text += (text.empty() ? "" : " ") + key_text(key);
    }
    return text;
  }
  default:
    return "W A S D, arrows";
  }
}

class ImGuiPanel : public Panel {
public:
  explicit ImGuiPanel(SDL_Renderer *renderer)
      : renderer_{renderer} {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.Fonts->AddFontDefaultVector();
    apply_style();
    if (renderer_ != nullptr) {
      ImGui_ImplSDLRenderer3_Init(renderer_);
    } else {
      ImGui_ImplOpenGL3_Init("#version 330 core");
    }
  }

  ~ImGuiPanel() override {
    if (renderer_ != nullptr) {
      ImGui_ImplSDLRenderer3_Shutdown();
    } else {
      ImGui_ImplOpenGL3_Shutdown();
    }
    ImGui::DestroyContext();
  }

  ImGuiPanel(const ImGuiPanel &) = delete;
  ImGuiPanel &operator=(const ImGuiPanel &) = delete;

  bool handle_event(const gp::misc::Event &event) override {
    using gp::misc::Event;
    auto &io = ImGui::GetIO();
    switch (event.type()) {
    case Event::Type::MouseMove:
      io.AddMousePosEvent(event.mouse_move().x, event.mouse_move().y);
      // A drag that began on the scene goes on over the panel, and the other way round.
      return io.WantCaptureMouse && !scene_drag_;
    case Event::Type::MouseButton: {
      const auto pressed = event.mouse_button().action == Event::Action::Pressed;
      const auto button = event.mouse_button().button == Event::MouseButton::Right
                              ? 1
                              : (event.mouse_button().button == Event::MouseButton::Middle ? 2 : 0);
      io.AddMouseButtonEvent(button, pressed);
      if (pressed) {
        scene_drag_ = !io.WantCaptureMouse;
        return !scene_drag_;
      }
      const auto was_scene_drag = scene_drag_;
      scene_drag_ = false;
      return !was_scene_drag;
    }
    case Event::Type::MouseScroll:
      io.AddMouseWheelEvent(event.mouse_scroll().horizontal, event.mouse_scroll().vertical);
      return io.WantCaptureMouse;
    case Event::Type::Key:
      if (const auto key = to_imgui_key(event.key().scan_code)) {
        io.AddKeyEvent(*key, event.key().action == Event::Action::Pressed);
      }
      return io.WantTextInput;
    case Event::Type::TextInput:
      io.AddInputCharactersUTF8(event.text_input().text.c_str());
      return io.WantTextInput;
    default:
      return false;
    }
  }

  void draw(Controls &controls,
            const std::string &title,
            const glm::vec2 &window_size,
            const float pixel_density,
            const float seconds) override {
    auto &io = ImGui::GetIO();
    io.DisplaySize = ImVec2{window_size.x, window_size.y};
    io.DisplayFramebufferScale = ImVec2{pixel_density, pixel_density};
    io.DeltaTime = seconds > 0.0f ? seconds : 1.0f / 60.0f;
    if (renderer_ != nullptr) {
      ImGui_ImplSDLRenderer3_NewFrame();
    } else {
      ImGui_ImplOpenGL3_NewFrame();
    }
    ImGui::NewFrame();
    ImGui::PushFont(nullptr, font_size);

    ImGui::SetNextWindowPos(ImVec2{window_size.x - panel_margin, panel_margin}, ImGuiCond_Always, ImVec2{1.0f, 0.0f});
    ImGui::SetNextWindowSizeConstraints(ImVec2{panel_width, 0.0f},
                                        ImVec2{panel_width, std::max(window_size.y - 2.0f * panel_margin, 100.0f)});
    ImGui::Begin("##panel",
                 nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PushFont(nullptr, title_font_size);
    ImGui::TextUnformatted(title.c_str());
    ImGui::PopFont();
    ImGui::Spacing();

    for (std::size_t index = 0; index < controls.size(); ++index) {
      const auto &control = controls.at(index);
      if (control.visible()) {
        ImGui::PushID(static_cast<int>(index));
        draw_control(controls, index);
        ImGui::PopID();
      }
    }

    if (!controls.pointer_help().empty()) {
      ImGui::Spacing();
      ImGui::Separator();
      ImGui::Spacing();
      for (const auto &help : controls.pointer_help()) {
        // What it does on the left, how to do it on the right, or below when the two do not fit.
        const auto how = pointer_text(help);
        const auto how_width = ImGui::CalcTextSize(how.c_str()).x;
        const auto right = ImGui::GetWindowContentRegionMax().x;
        ImGui::TextUnformatted(help.label.c_str());
        ImGui::SameLine();
        if (ImGui::GetCursorPosX() + how_width <= right) {
          ImGui::SetCursorPosX(right - how_width);
        } else {
          ImGui::NewLine();
        }
        ImGui::TextColored(muted, "%s", how.c_str());
      }
    }
    ImGui::Spacing();
    ImGui::TextColored(muted, "Tab hides this panel");
    ImGui::End();

    ImGui::PopFont();
    ImGui::Render();
    if (renderer_ != nullptr) {
      // The scene may have set a scale of its own; the panel is in window coordinates.
      auto scale_x = 1.0f;
      auto scale_y = 1.0f;
      SDL_GetRenderScale(renderer_, &scale_x, &scale_y);
      SDL_SetRenderScale(renderer_, pixel_density, pixel_density);
      ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
      SDL_SetRenderScale(renderer_, scale_x, scale_y);
    } else {
      ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
  }

  bool wants_text_input() const override { return ImGui::GetIO().WantTextInput; }

private:
  static void draw_control(Controls &controls, const std::size_t index) {
    const auto &control = controls.at(index);
    const auto full_width = ImGui::GetContentRegionAvail().x;
    switch (control.kind()) {
    case Control::Kind::Toggle: {
      auto value = control.value() >= 0.5;
      if (ImGui::Checkbox(control.label().c_str(), &value)) {
        controls.set(index, value ? 1.0 : 0.0);
      }
      draw_keys(control);
    } break;
    case Control::Kind::Action:
      if (ImGui::Button(control.label().c_str(), ImVec2{full_width * 0.62f, 0.0f})) {
        controls.trigger(index);
      }
      draw_keys(control);
      break;
    case Control::Kind::Range: {
      ImGui::TextUnformatted(control.label().c_str());
      draw_keys(control);
      ImGui::SetNextItemWidth(full_width);
      if (control.is_integer()) {
        auto value = static_cast<int>(control.value());
        if (ImGui::SliderInt("##value", &value, static_cast<int>(control.min()), static_cast<int>(control.max()))) {
          controls.set(index, value);
        }
      } else {
        auto value = static_cast<float>(control.value());
        if (ImGui::SliderFloat("##value",
                               &value,
                               static_cast<float>(control.min()),
                               static_cast<float>(control.max()),
                               "%.2f")) {
          controls.set(index, value);
        }
      }
    } break;
    case Control::Kind::Choice: {
      ImGui::TextUnformatted(control.label().c_str());
      draw_keys(control);
      const auto current = static_cast<std::size_t>(control.value());
      const auto &options = control.options();
      ImGui::SetNextItemWidth(full_width);
      if (ImGui::BeginCombo("##value", current < options.size() ? options[current].c_str() : "")) {
        for (std::size_t option = 0; option < options.size(); ++option) {
          if (ImGui::Selectable(options[option].c_str(), option == current)) {
            controls.set(index, static_cast<double>(option));
          }
        }
        ImGui::EndCombo();
      }
    } break;
    }
  }

  SDL_Renderer *renderer_{};
  bool scene_drag_{};
};
} // namespace

std::unique_ptr<Panel> Panel::create_for_opengl() { return std::make_unique<ImGuiPanel>(nullptr); }

std::unique_ptr<Panel> Panel::create_for_renderer(SDL_Renderer *renderer) {
  return std::make_unique<ImGuiPanel>(renderer);
}
} // namespace demo
