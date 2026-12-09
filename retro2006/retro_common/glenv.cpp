// glenv.dll recreated. The 2006 programs handle the same messages in their GLEnvProc as before. The layout and look
// follow the original WinAPI DLL, whose source is lost; they were read from its machine code:
// - flat buttons in a column on the left, 100 x 20 and touching. When idle they show only their text. Under the mouse
//   they get a raised two pixel bevel and bold text, and when pressed a sunken bevel and text moved by two pixels.
// - the scene in the middle, in a three pixel sunken frame, kept at 4:3 (or 8:3) unless the program asks for all of it.
// - label edits in a column on the right: a label above a white edit, right aligned, which reports every change.
// - a strip 110 pixels high at the bottom, with diagonal stripes and "OpenGL" in the bottom right corner.
// Shades are the base color plus 2.5 per step in every channel, as GetShadedColor did. The fonts are free lookalikes of
// Tahoma and Times New Roman. The original was drawn with GDI; this one uses Dear ImGui on SDL3 through
// gp::sdl::Scene3D, so it also works in a browser.

#include "legacy_gl_internal.hpp"

#include <glenv.h>

#include <gp/gl/gl.hpp>
#include <gp/misc/event.hpp>
#include <gp/sdl/scene_3d.hpp>
#include <gp/utils/utils.hpp>

#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <imgui.h>
#include <imgui_impl_opengl3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr auto max_timer_ticks_per_frame = 4;

// Layout of the original, in pixels (points here).
constexpr auto margin = 5.0f;
constexpr auto control_width = 100.0f;
constexpr auto button_height = 20.0f;
constexpr auto edit_height = 36.0f;
constexpr auto edit_spacing = 5.0f;
constexpr auto edit_box_top = 16.0f;
constexpr auto edit_box_height = 20.0f;
constexpr auto bottom_strip = 110.0f;
constexpr auto scene_frame = 3.0f;

constexpr auto button_font_size = 16.0f;
constexpr auto label_font_size = 16.0f;
constexpr auto edit_font_size = 13.0f;
constexpr auto graphic_font_size = 50.0f;
constexpr auto edit_max_chars = 10;

struct Button {
  std::string text{};
  UINT id{};
};

struct Edit {
  std::string label{};
  UINT id{};
  std::array<char, edit_max_chars + 1> text{};
  bool was_active{};
};

std::vector<Button> buttons;
std::vector<Edit> edits;
RetroHandle window_handle;

struct Fonts {
  ImFont *button{};
  ImFont *button_bold{};
  ImFont *label{};
  ImFont *edit{};
  ImFont *graphic{};
};

ImU32 shaded(const COLORREF color, const int step) {
  const auto channel = [step](const int value) {
    return static_cast<int>(std::clamp(static_cast<double>(value) + 2.5 * step, 0.0, 255.0));
  };
  return IM_COL32(channel(GetRValue(color)), channel(GetGValue(color)), channel(GetBValue(color)), 255);
}

// _gcvt(value, 7) of the C runtime of 2006: 7 significant digits, and always a decimal point ("100.").
void format_value(const double value, std::array<char, edit_max_chars + 1> &text) {
  std::array<char, 32> buffer{};
  std::snprintf(buffer.data(), buffer.size(), "%.7g", value);
  std::string result = buffer.data();
  if (result.find_first_of(".en") == std::string::npos) {
    result += '.';
  }
  std::snprintf(text.data(), text.size(), "%s", result.c_str());
}

// ConvertStringToDouble of the original: keeps signs and digits, takes the first comma or period as the decimal point.
double parse_value(const char *text) {
  std::string filtered;
  auto has_point = false;
  for (const auto *c = text; *c != '\0'; ++c) {
    if ((*c >= '0' && *c <= '9') || *c == '+' || *c == '-') {
      filtered += *c;
    } else if ((*c == '.' || *c == ',') && !has_point) {
      filtered += '.';
      has_point = true;
    }
  }
  return std::atof(filtered.c_str());
}

std::optional<ImGuiKey> to_imgui_key(const gp::misc::Event::ScanCode scan_code) {
  using gp::misc::Event;
  switch (scan_code) {
  case Event::ScanCode::Backspace:
    return ImGuiKey_Backspace;
  case Event::ScanCode::Delete:
    return ImGuiKey_Delete;
  case Event::ScanCode::Return:
  case Event::ScanCode::NumericKeypadEnter:
    return ImGuiKey_Enter;
  case Event::ScanCode::Escape:
    return ImGuiKey_Escape;
  case Event::ScanCode::Tab:
    return ImGuiKey_Tab;
  case Event::ScanCode::Left:
    return ImGuiKey_LeftArrow;
  case Event::ScanCode::Right:
    return ImGuiKey_RightArrow;
  case Event::ScanCode::Home:
    return ImGuiKey_Home;
  case Event::ScanCode::End:
    return ImGuiKey_End;
  default:
    return std::nullopt;
  }
}

// gp has no text input events, so the characters an edit needs (a number) come from the key codes.
std::optional<char> to_character(const gp::misc::Event::ScanCode scan_code) {
  using gp::misc::Event;
  const auto code = static_cast<int>(scan_code);
  if (code >= static_cast<int>(Event::ScanCode::Number0) && code <= static_cast<int>(Event::ScanCode::Number9)) {
    return static_cast<char>('0' + code - static_cast<int>(Event::ScanCode::Number0));
  }
  switch (scan_code) {
  case Event::ScanCode::Period:
  case Event::ScanCode::NumericKeypadPeriod:
    return '.';
  case Event::ScanCode::Comma:
    return ',';
  case Event::ScanCode::Minus:
  case Event::ScanCode::NumericKeypadMinus:
    return '-';
  default:
    return std::nullopt;
  }
}

class Environment : public gp::sdl::Scene3D {
public:
  explicit Environment(const GLENVINIT &config)
      : config_{config} {}

private:
  void loop(const gp::misc::Event &event) override {
    using gp::misc::Event;
    switch (event.type()) {
    case Event::Type::Init:
      on_init();
      break;
    case Event::Type::Quit:
      on_quit();
      break;
    case Event::Type::Redraw:
      on_redraw(event.timestamp());
      break;
    case Event::Type::MouseButton:
      on_mouse_button(event.mouse_button());
      break;
    case Event::Type::MouseMove:
      on_mouse_move(event.mouse_move());
      break;
    case Event::Type::MouseScroll:
      on_mouse_scroll(event.mouse_scroll());
      break;
    case Event::Type::Key:
      on_key(event.key());
      break;
    default:
      break;
    }
  }

  void send(const UINT id, const UINT message, const LONG param) { config_.lpfnProcFun(id, message, param); }

  void on_init() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    load_fonts();
    apply_style();
#ifdef __EMSCRIPTEN__
    ImGui_ImplOpenGL3_Init("#version 300 es");
#else
    ImGui_ImplOpenGL3_Init("#version 330 core");
#endif

    SDL_GL_SetSwapInterval(1);
    retro::init_legacy_gl();
    glGenFramebuffers(1, &scene_framebuffer_);
    glGenTextures(1, &scene_texture_);
    glGenRenderbuffers(1, &scene_depth_);
    update_layout();

    send(0, GLENV_MAIN_CREATE, 0);
    send(0, GLENV_SCENE_CREATESCENE, reinterpret_cast<LONG>(&window_handle));
    send_size();
    send(0, GLENV_SCENE_PAINT, 0);
    restore_window_framebuffer();
  }

  void on_quit() {
    retro::set_render_target(scene_framebuffer_, scene_texture_, scene_pixels_.x, scene_pixels_.y, pixel_scale_);
    send(0, GLENV_MAIN_DESTROY, reinterpret_cast<LONG>(&window_handle));
    retro::shutdown_legacy_gl();
    glDeleteFramebuffers(1, &scene_framebuffer_);
    glDeleteTextures(1, &scene_texture_);
    glDeleteRenderbuffers(1, &scene_depth_);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();
  }

  void on_redraw(const std::uint64_t timestamp) {
    if (update_layout()) {
      send_size();
      send(0, GLENV_SCENE_PAINT, 0);
    }

    // GLENV_SCENE_TIMER every uiTimerMS, as the original WM_TIMER; the programs redraw in their timer handler.
    if (last_timestamp_ == 0) {
      last_timestamp_ = timestamp;
    }
    timer_ms_ += static_cast<double>(timestamp - last_timestamp_);
    last_timestamp_ = timestamp;
    const auto interval = static_cast<double>(std::max(config_.uiTimerMS, 1U));
    auto ticks = 0;
    while (timer_ms_ >= interval && ticks < max_timer_ticks_per_frame) {
      timer_ms_ -= interval;
      ++ticks;
      retro::set_render_target(scene_framebuffer_, scene_texture_, scene_pixels_.x, scene_pixels_.y, pixel_scale_);
      send(0, GLENV_SCENE_TIMER, 0);
    }
    if (ticks == max_timer_ticks_per_frame) {
      timer_ms_ = 0.0;
    }
    restore_window_framebuffer();

    present(static_cast<float>(timestamp - last_frame_timestamp_) / 1000.0f);
    last_frame_timestamp_ = timestamp;
    swap_buffers();
  }

  void on_mouse_button(const gp::misc::Event::MouseButtonData &data) {
    using gp::misc::Event;
    auto &io = ImGui::GetIO();
    const auto pressed = data.action == Event::Action::Pressed;
    auto imgui_button = 0;
    auto glenv_button = GLENV_MB_LEFT;
    switch (data.button) {
    case Event::MouseButton::Right:
      imgui_button = 1;
      glenv_button = GLENV_MB_RIGHT;
      break;
    case Event::MouseButton::Middle:
      imgui_button = 2;
      glenv_button = GLENV_MB_MIDDLE;
      break;
    default:
      break;
    }
    io.AddMouseButtonEvent(imgui_button, pressed);
    if (pressed && !drag_button_ && in_scene(mouse_)) {
      drag_button_ = glenv_button;
    } else if (!pressed && drag_button_ == glenv_button) {
      drag_button_.reset();
    }
  }

  void on_mouse_move(const gp::misc::Event::MouseMoveData &data) {
    mouse_ = ImVec2{data.x, data.y};
    ImGui::GetIO().AddMousePosEvent(data.x, data.y);
    if (drag_button_) {
      auto point = MMOVEPT{*drag_button_, data.x_rel, data.y_rel};
      send(0, GLENV_SCENE_MOUSEMOVE, reinterpret_cast<LONG>(&point));
    }
  }

  // The original window passed the wheel to the scene wherever the mouse was.
  void on_mouse_scroll(const gp::misc::Event::MouseScrollData &data) {
    ImGui::GetIO().AddMouseWheelEvent(data.horizontal, data.vertical);
    if (data.vertical != 0.0f) {
      send(0, GLENV_SCENE_MWHEELMOVE, data.vertical > 0.0f ? GLENV_WHEEL_UP : GLENV_WHEEL_DOWN);
    }
  }

  void on_key(const gp::misc::Event::KeyData &data) {
    auto &io = ImGui::GetIO();
    const auto pressed = data.action == gp::misc::Event::Action::Pressed;
    if (const auto key = to_imgui_key(data.scan_code)) {
      io.AddKeyEvent(*key, pressed);
    }
    if (pressed) {
      if (const auto character = to_character(data.scan_code)) {
        io.AddInputCharacter(static_cast<unsigned int>(*character));
      }
    }
  }

  // Returns true when the scene size changed.
  bool update_layout() {
    auto *window = SDL_GL_GetCurrentWindow();
    int points_width{};
    int points_height{};
    int pixels_width{};
    int pixels_height{};
    SDL_GetWindowSize(window, &points_width, &points_height);
    SDL_GetWindowSizeInPixels(window, &pixels_width, &pixels_height);
    window_points_ = ImVec2{static_cast<float>(points_width), static_cast<float>(points_height)};
    window_pixels_ = {pixels_width, pixels_height};
    pixel_scale_ = points_width > 0 ? static_cast<float>(pixels_width) / static_cast<float>(points_width) : 1.0f;

    // The frame between the two columns (GLMain), and the scene in it (SpecialMoveWindow).
    frame_min_ = ImVec2{control_width + 2.0f * margin, 0.0f};
    frame_max_ =
        ImVec2{std::max(window_points_.x - control_width - 2.0f * margin, frame_min_.x + 2.0f * scene_frame + 1.0f),
               std::max(window_points_.y - bottom_strip, 2.0f * scene_frame + 1.0f)};
    const auto inner =
        ImVec2{frame_max_.x - frame_min_.x - 2.0f * scene_frame, frame_max_.y - frame_min_.y - 2.0f * scene_frame};
    auto scene_size = inner;
    if (config_.uiSceneType == GLENV_ST_NORMAL || config_.uiSceneType == GLENV_ST_PANORAMIC) {
      const auto aspect_x = config_.uiSceneType == GLENV_ST_NORMAL ? 4.0f : 8.0f;
      const auto unit = std::min(inner.x / aspect_x, inner.y / 3.0f);
      scene_size = ImVec2{std::floor(unit * aspect_x), std::floor(unit * 3.0f)};
    }
    const auto scene_points = ImVec2{std::max(scene_size.x, 1.0f), std::max(scene_size.y, 1.0f)};
    scene_min_ = ImVec2{frame_min_.x + scene_frame + std::floor((inner.x - scene_points.x) * 0.5f),
                        frame_min_.y + scene_frame + std::floor((inner.y - scene_points.y) * 0.5f)};

    const auto scene_pixels = glm::ivec2{std::max(static_cast<int>(std::lround(scene_points.x * pixel_scale_)), 1),
                                         std::max(static_cast<int>(std::lround(scene_points.y * pixel_scale_)), 1)};
    if (scene_pixels == scene_pixels_ && scene_points.x == scene_points_.x && scene_points.y == scene_points_.y) {
      return false;
    }
    scene_points_ = scene_points;
    scene_pixels_ = scene_pixels;

    glBindTexture(GL_TEXTURE_2D, scene_texture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, scene_pixels_.x, scene_pixels_.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindRenderbuffer(GL_RENDERBUFFER, scene_depth_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, scene_pixels_.x, scene_pixels_.y);
    glBindFramebuffer(GL_FRAMEBUFFER, scene_framebuffer_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, scene_texture_, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, scene_depth_);
    restore_window_framebuffer();
    return true;
  }

  void send_size() {
    retro::set_render_target(scene_framebuffer_, scene_texture_, scene_pixels_.x, scene_pixels_.y, pixel_scale_);
    auto size = SCSIZE{scene_points_.x, scene_points_.y};
    send(0, GLENV_SCENE_SIZE, reinterpret_cast<LONG>(&size));
    restore_window_framebuffer();
  }

  static void restore_window_framebuffer() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

  bool in_scene(const ImVec2 &point) const {
    return point.x >= scene_min_.x && point.y >= scene_min_.y && point.x < scene_min_.x + scene_points_.x &&
           point.y < scene_min_.y + scene_points_.y;
  }

  void present(const float seconds) {
    // The programs may leave any state behind; the panel and the copy need these.
    GLboolean color_mask[4]{};
    glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);
    GLfloat clear_color[4]{};
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clear_color);
    GLint viewport[4]{};
    glGetIntegerv(GL_VIEWPORT, viewport);
    const auto scissor = glIsEnabled(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_SCISSOR_TEST);

    glViewport(0, 0, window_pixels_.x, window_pixels_.y);
    const auto base = config_.crBaseColor;
    glClearColor(static_cast<float>(GetRValue(base)) / 255.0f,
                 static_cast<float>(GetGValue(base)) / 255.0f,
                 static_cast<float>(GetBValue(base)) / 255.0f,
                 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    draw_window(seconds);

    // The scene goes over its place in the frame; OpenGL counts window rows from the bottom.
    const auto x0 = static_cast<int>(std::lround(scene_min_.x * pixel_scale_));
    const auto y1 = window_pixels_.y - static_cast<int>(std::lround(scene_min_.y * pixel_scale_));
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene_framebuffer_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0,
                      0,
                      scene_pixels_.x,
                      scene_pixels_.y,
                      x0,
                      y1 - scene_pixels_.y,
                      x0 + scene_pixels_.x,
                      y1,
                      GL_COLOR_BUFFER_BIT,
                      GL_NEAREST);
    restore_window_framebuffer();

    glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    if (scissor == GL_TRUE) {
      glEnable(GL_SCISSOR_TEST);
    }
  }

  void draw_window(const float seconds) {
    auto &io = ImGui::GetIO();
    io.DisplaySize = window_points_;
    io.DisplayFramebufferScale = ImVec2{pixel_scale_, pixel_scale_};
    io.DeltaTime = seconds > 0.0f ? seconds : 1.0f / 60.0f;
    ImGui::GetStyle().FontScaleDpi = 1.0f;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2{0.0f, 0.0f});
    ImGui::SetNextWindowSize(window_points_);
    ImGui::Begin("glenv",
                 nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus |
                     ImGuiWindowFlags_NoScrollWithMouse);
    auto *draw_list = ImGui::GetWindowDrawList();
    if (config_.bGraphic) {
      draw_graphic(*draw_list);
    }
    draw_scene_frame(*draw_list);
    const auto pushed_button = draw_buttons(*draw_list);
    const auto changed_value = draw_edits(*draw_list);
    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // The programs change the controls in their handlers, so they hear about them after the frame is drawn.
    retro::set_render_target(scene_framebuffer_, scene_texture_, scene_pixels_.x, scene_pixels_.y, pixel_scale_);
    if (changed_value) {
      auto value = changed_value->second;
      send(changed_value->first, GLENV_MAIN_VALUECHANGE, reinterpret_cast<LONG>(&value));
    }
    if (pushed_button) {
      send(*pushed_button, GLENV_MAIN_BUTTONPUSHED, 0);
    }
    restore_window_framebuffer();
  }

  // DrawGraphic: lighter diagonal stripes across the bottom right corner and a heavy, underlined "OpenGL" turned by
  // 45 degrees, darker than the base color.
  void draw_graphic(ImDrawList &draw_list) const {
    const auto w = window_points_.x;
    const auto h = window_points_.y;
    const auto stripe_color = shaded(config_.crBaseColor, 10);
    draw_list.AddLine(ImVec2{w - 100.0f, h + 50.0f}, ImVec2{w + 50.0f, h - 100.0f}, stripe_color, 100.0f);
    for (const auto offset : {200.0f, 247.0f, 294.0f}) {
      draw_list.AddLine(ImVec2{w - offset, h + 50.0f}, ImVec2{w + 50.0f, h - offset}, stripe_color, 25.0f);
    }

    // The DLL asks DrawText for DT_RIGHT | DT_VCENTER in (w - 200, h - 200, w, h + 11), but GDI placed the turned text
    // in the corner itself, clear of the scene frame. It is centred on the diagonal 70 pixels in from the corner.
    const auto *text = "OpenGL";
    auto *font = fonts_.graphic;
    const auto size = font->CalcTextSizeA(graphic_font_size, FLT_MAX, 0.0f, text);
    const auto center = ImVec2{w - 70.0f, h - 70.0f};
    const auto origin = ImVec2{center.x - size.x * 0.5f, center.y - size.y * 0.5f};
    const auto text_color = shaded(config_.crBaseColor, -25);
    const auto first_vertex = draw_list.VtxBuffer.Size;
    draw_list.AddText(font, graphic_font_size, origin, text_color, text);
    const auto baked = font->GetFontBaked(graphic_font_size);
    const auto underline_y = origin.y + baked->Ascent + graphic_font_size * 0.08f;
    draw_list.AddLine(ImVec2{origin.x, underline_y},
                      ImVec2{origin.x + size.x, underline_y},
                      text_color,
                      graphic_font_size * 0.06f);
    const auto c = std::cos(glm::radians(45.0f));
    const auto s = std::sin(glm::radians(45.0f));
    for (auto i = first_vertex; i < draw_list.VtxBuffer.Size; ++i) {
      auto &position = draw_list.VtxBuffer[i].pos;
      const auto dx = position.x - center.x;
      const auto dy = position.y - center.y;
      position = ImVec2{center.x + dx * c + dy * s, center.y - dx * s + dy * c};
    }
  }

  // GLMain: the frame window is a child of the main one, so it covers the graphic; three dark lines on the top and
  // left, three light ones on the bottom and right.
  void draw_scene_frame(ImDrawList &draw_list) const {
    const auto base = shaded(config_.crBaseColor, 0);
    draw_list.AddRectFilled(frame_min_, frame_max_, base);
    const auto dark = shaded(config_.crBaseColor, -30);
    const auto light = shaded(config_.crBaseColor, 30);
    for (auto i = 0; i < static_cast<int>(scene_frame); ++i) {
      const auto d = static_cast<float>(i);
      const auto left = frame_min_.x + d;
      const auto top = frame_min_.y + d;
      const auto right = frame_max_.x - d - 1.0f;
      const auto bottom = frame_max_.y - d - 1.0f;
      draw_list.AddRectFilled(ImVec2{left, top}, ImVec2{right, top + 1.0f}, dark);
      draw_list.AddRectFilled(ImVec2{left, top}, ImVec2{left + 1.0f, bottom}, dark);
      draw_list.AddRectFilled(ImVec2{left, bottom}, ImVec2{right + 1.0f, bottom + 1.0f}, light);
      draw_list.AddRectFilled(ImVec2{right, top}, ImVec2{right + 1.0f, bottom + 1.0f}, light);
    }
  }

  // FLATBUTTON: only text until the mouse is over it.
  std::optional<UINT> draw_buttons(ImDrawList &draw_list) const {
    std::optional<UINT> pushed;
    auto y = margin;
    for (const auto &button : buttons) {
      const auto min = ImVec2{margin, y};
      const auto max = ImVec2{margin + control_width, y + button_height};
      ImGui::SetCursorScreenPos(min);
      ImGui::PushID(static_cast<int>(button.id));
      if (ImGui::InvisibleButton("##button", ImVec2{control_width, button_height})) {
        pushed = button.id;
      }
      ImGui::PopID();
      const auto hovered = ImGui::IsItemHovered();
      const auto pressed = ImGui::IsItemActive() && hovered;

      if (hovered || pressed) {
        draw_list.AddRectFilled(min, max, shaded(config_.crBaseColor, pressed ? -10 : 0));
        const auto sign = pressed ? -1 : 1;
        draw_bevel(draw_list,
                   min,
                   max,
                   0.0f,
                   shaded(config_.crBaseColor, 30 * sign),
                   shaded(config_.crBaseColor, -30 * sign));
        draw_bevel(draw_list,
                   min,
                   max,
                   1.0f,
                   shaded(config_.crBaseColor, 15 * sign),
                   shaded(config_.crBaseColor, -15 * sign));
      }

      auto *font = hovered && !pressed ? fonts_.button_bold : fonts_.button;
      const auto size = font->CalcTextSizeA(button_font_size, FLT_MAX, 0.0f, button.text.c_str());
      const auto shift = pressed ? 2.0f : 0.0f;
      const auto position = ImVec2{std::floor(min.x + (control_width - size.x) * 0.5f) + shift,
                                   std::floor(min.y + (button_height - size.y) * 0.5f) + shift};
      draw_list.PushClipRect(min, max, true);
      draw_list.AddText(font, button_font_size, position, IM_COL32_BLACK, button.text.c_str());
      draw_list.PopClipRect();
      y += button_height;
    }
    return pushed;
  }

  // Lines on the top and left in one color and on the bottom and right in another, inset by `inset`.
  static void draw_bevel(ImDrawList &draw_list,
                         const ImVec2 &min,
                         const ImVec2 &max,
                         const float inset,
                         const ImU32 top_left,
                         const ImU32 bottom_right) {
    const auto left = min.x + inset;
    const auto top = min.y + inset;
    const auto right = max.x - 1.0f - inset;
    const auto bottom = max.y - 1.0f - inset;
    draw_list.AddRectFilled(ImVec2{left, top}, ImVec2{right, top + 1.0f}, top_left);
    draw_list.AddRectFilled(ImVec2{left, top}, ImVec2{left + 1.0f, bottom}, top_left);
    draw_list.AddRectFilled(ImVec2{left, bottom}, ImVec2{right + 1.0f, bottom + 1.0f}, bottom_right);
    draw_list.AddRectFilled(ImVec2{right, top}, ImVec2{right + 1.0f, bottom + 1.0f}, bottom_right);
  }

  // LABELEDIT: the label in Times New Roman above a bordered edit with the value aligned right.
  std::optional<std::pair<UINT, double>> draw_edits(ImDrawList &draw_list) {
    std::optional<std::pair<UINT, double>> changed;
    const auto x = window_points_.x - control_width - margin;
    auto y = margin;
    for (auto &edit : edits) {
      draw_list.AddText(fonts_.label, label_font_size, ImVec2{x, y}, IM_COL32_BLACK, edit.label.c_str());

      const auto box_min = ImVec2{x, y + edit_box_top};
      ImGui::SetCursorScreenPos(box_min);
      ImGui::SetNextItemWidth(control_width);
      ImGui::PushID(static_cast<int>(edit.id));
      ImGui::PushFont(fonts_.edit, edit_font_size);
      if (!edit.was_active) {
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 0, 0, 0));
      }
      if (ImGui::InputText("##value", edit.text.data(), edit.text.size())) {
        changed = std::make_pair(edit.id, parse_value(edit.text.data()));
      }
      if (!edit.was_active) {
        ImGui::PopStyleColor();
        // The Windows edit kept its text on the right while it was not being typed in.
        const auto box_max = ImGui::GetItemRectMax();
        const auto size = fonts_.edit->CalcTextSizeA(edit_font_size, FLT_MAX, 0.0f, edit.text.data());
        const auto padding = ImGui::GetStyle().FramePadding;
        draw_list.AddText(fonts_.edit,
                          edit_font_size,
                          ImVec2{box_max.x - padding.x - size.x, box_min.y + padding.y},
                          IM_COL32_BLACK,
                          edit.text.data());
      }
      edit.was_active = ImGui::IsItemActive();
      ImGui::PopFont();
      ImGui::PopID();
      y += edit_height + edit_spacing;
    }
    return changed;
  }

  void load_fonts() {
    auto &io = ImGui::GetIO();
    const auto load = [&io](const char *file, const float size) {
      auto *font = io.Fonts->AddFontFromFileTTF((std::string{"fonts/"} + file).c_str(), size);
      return font != nullptr ? font : io.Fonts->AddFontDefault();
    };
    fonts_.button = load("DejaVuSansCondensed.ttf", button_font_size);
    fonts_.button_bold = load("DejaVuSansCondensed-Bold.ttf", button_font_size);
    fonts_.label = load("LiberationSerif-Regular.ttf", label_font_size);
    fonts_.edit = load("DejaVuSansCondensed-Bold.ttf", edit_font_size);
    fonts_.graphic = load("LiberationSerif-Bold.ttf", graphic_font_size);
    io.FontDefault = fonts_.button;
  }

  // The Windows edit control: white, a one pixel black border, square corners.
  static void apply_style() {
    ImGui::StyleColorsLight();
    auto &style = ImGui::GetStyle();
    style.WindowPadding = ImVec2{0.0f, 0.0f};
    style.WindowBorderSize = 0.0f;
    style.WindowRounding = 0.0f;
    style.FrameRounding = 0.0f;
    style.FrameBorderSize = 1.0f;
    style.FramePadding = ImVec2{3.0f, (edit_box_height - edit_font_size) * 0.5f};
    auto *colors = style.Colors;
    colors[ImGuiCol_Text] = ImVec4{0.0f, 0.0f, 0.0f, 1.0f};
    colors[ImGuiCol_FrameBg] = ImVec4{1.0f, 1.0f, 1.0f, 1.0f};
    colors[ImGuiCol_FrameBgHovered] = colors[ImGuiCol_FrameBg];
    colors[ImGuiCol_FrameBgActive] = colors[ImGuiCol_FrameBg];
    colors[ImGuiCol_Border] = ImVec4{0.0f, 0.0f, 0.0f, 1.0f};
    colors[ImGuiCol_TextSelectedBg] = ImVec4{0.6f, 0.75f, 1.0f, 1.0f}; // light, as the text stays black
    colors[ImGuiCol_NavCursor] = ImVec4{0.0f, 0.0f, 0.0f, 0.0f};
  }

  GLENVINIT config_;
  Fonts fonts_{};
  GLuint scene_framebuffer_{};
  GLuint scene_texture_{};
  GLuint scene_depth_{};
  ImVec2 window_points_{};
  glm::ivec2 window_pixels_{};
  ImVec2 frame_min_{};
  ImVec2 frame_max_{};
  ImVec2 scene_min_{};
  ImVec2 scene_points_{};
  glm::ivec2 scene_pixels_{};
  float pixel_scale_{1.0f};
  ImVec2 mouse_{-1.0f, -1.0f};
  std::optional<UINT> drag_button_{};
  std::uint64_t last_timestamp_{};
  std::uint64_t last_frame_timestamp_{};
  double timer_ms_{};
};
} // namespace

void InitEnvironment(GLENVINIT *init) {
  gp::utils::set_working_directory();
  static Environment environment{*init}; // lives as long as the program, also after main returns in a browser
  environment.init(static_cast<int>(init->uiSizeX),
                   static_cast<int>(init->uiSizeY),
                   init->lpstrHeader != nullptr ? init->lpstrHeader : "OpenGL Environment");
  environment.exec();
}

void AddButton(const char *text, const UINT id) { buttons.push_back({text, id}); }

void AddEdit(const char *label, const UINT id) {
  Edit edit{label, id};
  format_value(0.0, edit.text);
  edits.push_back(edit);
}

void DelButton(const UINT id) {
  std::erase_if(buttons, [id](const Button &button) { return button.id == id; });
}

void DelEdit(const UINT id) {
  std::erase_if(edits, [id](const Edit &edit) { return edit.id == id; });
}

void DelAllButtons() { buttons.clear(); }

void DelAllEdits() { edits.clear(); }

// _itoa
void SetValuei(const int value, const UINT id) {
  for (auto &edit : edits) {
    if (edit.id == id) {
      std::snprintf(edit.text.data(), edit.text.size(), "%d", value);
    }
  }
}

void SetValued(const double value, const UINT id) {
  for (auto &edit : edits) {
    if (edit.id == id) {
      format_value(value, edit.text);
    }
  }
}

// Window and context handles: glenv owns both, so the programs' WGL calls only report success.
HDC GetDC(HWND hwnd) { return hwnd; }

int ReleaseDC(HWND, HDC) { return 1; }

int ChoosePixelFormat(HDC, const PIXELFORMATDESCRIPTOR *) { return 1; }

BOOL SetPixelFormat(HDC, int, const PIXELFORMATDESCRIPTOR *) { return TRUE; }

BOOL SwapBuffers(HDC) { return TRUE; } // glenv shows the scene after every timer tick

HGLRC wglCreateContext(HDC hdc) { return hdc; }

BOOL wglMakeCurrent(HDC, HGLRC) { return TRUE; }

BOOL wglDeleteContext(HGLRC) { return TRUE; }
