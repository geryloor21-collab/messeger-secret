// Veil - Windows Platform Implementation
// Copyright (C) 2024 Veil Contributors
//
// Custom window title bar with macOS-style controls on Windows

#ifndef VEIL_PLATFORM_WINDOWS_WINDOW_HPP
#define VEIL_PLATFORM_WINDOWS_WINDOW_HPP

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <functional>
#include <memory>
#include <optional>
#include <string_view>

#include "../../ui/components/macos_window_controls.hpp"

namespace veil::platform::windows {

// ============================================================================
// Windows Window
// ============================================================================

class Window {
public:
    struct Config {
        std::string_view title = "Veil";
        int x = 100;
        int y = 100;
        int width = 1200;
        int height = 800;
        bool resizable = true;
        bool fullscreen = false;
        bool decorations = false; // Custom title bar
        std::optional<std::string_view> icon_path;
    };
    
    Window() = default;
    ~Window();
    
    // Create window
    Result<void> create(const Config& config);
    
    // Message loop
    int run();
    
    // Close window
    void close();
    
    // Minimize
    void minimize();
    
    // Maximize/restore
    void toggle_maximize();
    [[nodiscard]] bool is_maximized() const;
    
    // Show/hide
    void show();
    void hide();
    
    // Get handle
    [[nodiscard]] HWND get_handle() const { return hwnd_; }
    
    // Get client rect
    [[nodiscard]] RECT get_client_rect() const;
    
    // Get window rect
    [[nodiscard]] RECT get_window_rect() const;
    
    // Set window rect
    void set_rect(int x, int y, int width, int height);
    
    // Set title
    void set_title(std::string_view title);
    
    // Set fullscreen
    void set_fullscreen(bool fullscreen);
    
    // Callbacks
    std::function<void(int width, int height)> on_resize;
    std::function<void()> on_close;
    std::function<void()> on_minimize;
    std::function<void()> on_maximize;
    std::function<void()> on_restore;
    std::function<void(int x, int y)> on_move;
    std::function<void()> on_focus;
    std::function<void()> on_blur;
    std::function<void()> on_paint;
    std::function<void()> on_mouse_enter;
    std::function<void()> on_mouse_leave;
    
private:
    HWND hwnd_ = nullptr;
    HINSTANCE hinstance_ = nullptr;
    Config config_;
    bool is_maximized_ = false;
    bool is_tracking_mouse_ = false;
    
    // Custom title bar handling
    bool is_dragging_ = false;
    int drag_start_x_ = 0;
    int drag_start_y_ = 0;
    
    // Window controls
    ui::macos_window_controls::Container window_controls_;
    
    // Non-client hit test result
    int hit_test_(int x, int y) const;
    
    // Window procedure
    static LRESULT CALLBACK window_proc_(HWND hwnd, UINT msg, 
                                         WPARAM wparam, LPARAM lparam);
    LRESULT window_proc(UINT msg, WPARAM wparam, LPARAM lparam);
    
    // Paint custom title bar
    void paint_title_bar_(HDC dc);
    
    // Handle mouse events for window controls
    void handle_mouse_event_(UINT msg, int x, int y);
};

// ============================================================================
// Result type
// ============================================================================

enum class WindowError {
    CREATE_FAILED,
    REGISTER_CLASS_FAILED,
    INVALID_CONFIG,
};

template<typename T>
using Result = std::expected<T, WindowError>;

} // namespace veil::platform::windows

#endif // VEIL_PLATFORM_WINDOWS_WINDOW_HPP
