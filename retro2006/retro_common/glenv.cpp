// glenv.dll recreated: a window with the OpenGL scene on the left and a panel of buttons and number edits on the
// right, driven by the same messages the 2006 programs handle in their GLEnvProc. The original was a WinAPI DLL;
// this one draws the panel with Dear ImGui and runs on SDL3 through gp::sdl::Scene3D, so it also works in a browser.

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
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr auto panel_width = 190.0f; // points
constexpr auto max_timer_ticks_per_frame = 4;

struct Button {
  std::string text{};
  UINT id{};
};

struct Edit {
  std::string label{};
  UINT id{};
  double value{};
};

std::vector<Button> buttons;
std::vector<Edit> edits;
RetroHandle window_handle;

ImVec4 to_imgui_color(const COLORREF color, const float scale = 1.0f) {
  return ImVec4{std::min(static_cast<float>(GetRValue(color)) / 255.0f * scale, 1.0f),
                std::min(static_cast<float>(GetGValue(color)) / 255.0f * scale, 1.0f),
                std::min(static_cast<float>(GetBValue(color)) / 255.0f * scale, 1.0f),
                1.0f};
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
  case Event::ScanCode::Comma:
  case Event::ScanCode::NumericKeypadPeriod:
    return '.';
  case Event::ScanCode::Minus:
  case Event::ScanCode::NumericKeypadMinus:
    return '-';
  case Event::ScanCode::E:
    return 'e';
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
    if (pressed && !drag_button_ && in_scene(mouse_) && !io.WantCaptureMouse) {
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

  void on_mouse_scroll(const gp::misc::Event::MouseScrollData &data) {
    auto &io = ImGui::GetIO();
    io.AddMouseWheelEvent(data.horizontal, data.vertical);
    if (data.vertical != 0.0f && in_scene(mouse_) && !io.WantCaptureMouse) {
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

    const auto scene_points = ImVec2{std::max(window_points_.x - panel_width, 1.0f), std::max(window_points_.y, 1.0f)};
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
    return point.x >= 0.0f && point.y >= 0.0f && point.x < scene_points_.x && point.y < scene_points_.y;
  }

  void present(const float seconds) {
    // The programs may leave any state behind; the copy and the panel need these.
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
    const auto base = to_imgui_color(config_.crBaseColor);
    glClearColor(base.x, base.y, base.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // The scene goes to the top left corner; OpenGL counts window rows from the bottom.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene_framebuffer_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    const auto top = window_pixels_.y;
    glBlitFramebuffer(0,
                      0,
                      scene_pixels_.x,
                      scene_pixels_.y,
                      0,
                      top - scene_pixels_.y,
                      scene_pixels_.x,
                      top,
                      GL_COLOR_BUFFER_BIT,
                      GL_NEAREST);
    restore_window_framebuffer();

    draw_panel(seconds);

    glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    if (scissor == GL_TRUE) {
      glEnable(GL_SCISSOR_TEST);
    }
  }

  void draw_panel(const float seconds) {
    auto &io = ImGui::GetIO();
    io.DisplaySize = window_points_;
    io.DisplayFramebufferScale = ImVec2{pixel_scale_, pixel_scale_};
    io.DeltaTime = seconds > 0.0f ? seconds : 1.0f / 60.0f;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    std::optional<UINT> pushed_button;
    std::optional<std::pair<UINT, double>> changed_value;

    ImGui::SetNextWindowPos(ImVec2{scene_points_.x, 0.0f});
    ImGui::SetNextWindowSize(ImVec2{panel_width, window_points_.y});
    ImGui::Begin("glenv",
                 nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
    for (const auto &button : buttons) {
      if (ImGui::Button(button.text.c_str(), ImVec2{-1.0f, 0.0f})) {
        pushed_button = button.id;
      }
    }
    if (!edits.empty()) {
      ImGui::Separator();
    }
    for (auto &edit : edits) {
      ImGui::PushID(static_cast<int>(edit.id));
      ImGui::TextUnformatted(edit.label.c_str());
      ImGui::SetNextItemWidth(-1.0f);
      const auto magnitude = std::abs(edit.value);
      const auto step = magnitude >= 1.0 ? std::pow(10.0, std::floor(std::log10(magnitude)) - 1.0) : 0.1;
      if (ImGui::InputDouble("##value", &edit.value, step, step * 10.0, "%.4g")) {
        changed_value = std::make_pair(edit.id, edit.value);
      }
      ImGui::PopID();
    }
    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // The programs change the panel in their handlers, so they hear about it after the panel is drawn.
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

  // A Windows 2000 look: the base color of the program, raised gray buttons, white edits, square corners.
  void apply_style() const {
    ImGui::StyleColorsLight();
    auto &style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 0.0f;
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 1.0f;
    style.WindowPadding = ImVec2{10.0f, 10.0f};
    style.ItemSpacing = ImVec2{6.0f, 6.0f};
    style.FramePadding = ImVec2{6.0f, 4.0f};

    const auto base = to_imgui_color(config_.crBaseColor);
    const auto dark_base = base.x + base.y + base.z < 1.2f;
    auto *colors = style.Colors;
    colors[ImGuiCol_WindowBg] = base;
    colors[ImGuiCol_Text] = dark_base ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f} : ImVec4{0.0f, 0.0f, 0.0f, 1.0f};
    colors[ImGuiCol_Button] = to_imgui_color(config_.crBaseColor, 1.05f);
    colors[ImGuiCol_ButtonHovered] = to_imgui_color(config_.crBaseColor, 1.12f);
    colors[ImGuiCol_ButtonActive] = to_imgui_color(config_.crBaseColor, 0.85f);
    colors[ImGuiCol_FrameBg] = ImVec4{1.0f, 1.0f, 1.0f, 1.0f};
    colors[ImGuiCol_FrameBgHovered] = ImVec4{1.0f, 1.0f, 1.0f, 1.0f};
    colors[ImGuiCol_FrameBgActive] = ImVec4{1.0f, 1.0f, 0.9f, 1.0f};
    colors[ImGuiCol_Border] = ImVec4{0.25f, 0.25f, 0.25f, 1.0f};
    colors[ImGuiCol_Separator] = ImVec4{0.5f, 0.5f, 0.5f, 1.0f};
    if (dark_base) {
      colors[ImGuiCol_FrameBg] = ImVec4{0.1f, 0.1f, 0.1f, 1.0f};
      colors[ImGuiCol_FrameBgHovered] = colors[ImGuiCol_FrameBg];
      colors[ImGuiCol_FrameBgActive] = ImVec4{0.15f, 0.15f, 0.15f, 1.0f};
    }
  }

  GLENVINIT config_;
  GLuint scene_framebuffer_{};
  GLuint scene_texture_{};
  GLuint scene_depth_{};
  ImVec2 window_points_{};
  glm::ivec2 window_pixels_{};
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
  environment.init(static_cast<int>(init->uiSizeX + static_cast<UINT>(panel_width)),
                   static_cast<int>(init->uiSizeY),
                   init->lpstrHeader != nullptr ? init->lpstrHeader : "OpenGL Environment");
  environment.exec();
}

void AddButton(const char *text, const UINT id) { buttons.push_back({text, id}); }

void AddEdit(const char *label, const UINT id) { edits.push_back({label, id, 0.0}); }

void DelButton(const UINT id) {
  std::erase_if(buttons, [id](const Button &button) { return button.id == id; });
}

void DelEdit(const UINT id) {
  std::erase_if(edits, [id](const Edit &edit) { return edit.id == id; });
}

void DelAllButtons() { buttons.clear(); }

void DelAllEdits() { edits.clear(); }

void SetValuei(const int value, const UINT id) { SetValued(static_cast<double>(value), id); }

void SetValued(const double value, const UINT id) {
  for (auto &edit : edits) {
    if (edit.id == id) {
      edit.value = value;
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
