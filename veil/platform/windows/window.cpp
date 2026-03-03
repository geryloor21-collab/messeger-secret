// Windows Platform Implementation
// Veil - Custom title bar with macOS controls

#include "window.hpp"
#include <windowsx.h>

namespace veil::platform::windows {

// ============================================================================
// Window Implementation
// ============================================================================

Window::~Window() {
    if (hwnd_) {
        UnregisterClass("VeilWindow", hinstance_);
    }
}

Result<void> Window::create(const Config& config) {
    config_ = config;
    
    hinstance_ = GetModuleHandle(nullptr);
    
    // Register window class
    WNDCLASSEX wc{};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = window_proc_;
    wc.hInstance = hinstance_;
    wc.lpszClassName = "VeilWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    
    if (!RegisterClassEx(&wc)) {
        return std::unexpected(WindowError::REGISTER_CLASS_FAILED);
    }
    
    // Create window
    DWORD style = WS_OVERLAPPEDWINDOW;
    if (!config_.decorations) {
        style = WS_POPUP | WS_SYSMENU;
    }
    
    hwnd_ = CreateWindowEx(
        0,
        "VeilWindow",
        config_.title.data(),
        style,
        config_.x, config_.y,
        config_.width, config_.height,
        nullptr, nullptr, hinstance_, this
    );
    
    if (!hwnd_) {
        return std::unexpected(WindowError::CREATE_FAILED);
    }
    
    return {};
}

int Window::run() {
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void Window::close() {
    if (hwnd_) {
        PostMessage(hwnd_, WM_CLOSE, 0, 0);
    }
}

void Window::minimize() {
    if (hwnd_) {
        ShowWindow(hwnd_, SW_MINIMIZE);
    }
}

void Window::toggle_maximize() {
    if (hwnd_) {
        if (is_maximized_) {
            ShowWindow(hwnd_, SW_RESTORE);
            is_maximized_ = false;
        } else {
            ShowWindow(hwnd_, SW_MAXIMIZE);
            is_maximized_ = true;
        }
    }
}

bool Window::is_maximized() const {
    return is_maximized_;
}

void Window::show() {
    if (hwnd_) {
        ShowWindow(hwnd_, SW_SHOW);
        UpdateWindow(hwnd_);
    }
}

void Window::hide() {
    if (hwnd_) {
        ShowWindow(hwnd_, SW_HIDE);
    }
}

RECT Window::get_client_rect() const {
    RECT rect{};
    if (hwnd_) {
        GetClientRect(hwnd_, &rect);
    }
    return rect;
}

RECT Window::get_window_rect() const {
    RECT rect{};
    if (hwnd_) {
        GetWindowRect(hwnd_, &rect);
    }
    return rect;
}

void Window::set_rect(int x, int y, int width, int height) {
    if (hwnd_) {
        SetWindowPos(hwnd_, nullptr, x, y, width, height, SWP_NOZORDER);
    }
}

void Window::set_title(std::string_view title) {
    if (hwnd_) {
        SetWindowText(hwnd_, title.data());
    }
}

void Window::set_fullscreen(bool fullscreen) {
    if (hwnd_) {
        if (fullscreen) {
            MONITORINFO mi{};
            mi.cbSize = sizeof(mi);
            GetMonitorInfo(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mi);
            SetWindowLong(hwnd_, GWL_STYLE, WS_POPUP | WS_SYSMENU);
            SetWindowPos(hwnd_, nullptr, 
                         mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        } else {
            SetWindowLong(hwnd_, GWL_STYLE, WS_OVERLAPPEDWINDOW);
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, 
                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    }
}

int Window::hit_test_(int x, int y) const {
    // Custom title bar hit testing for macOS controls area
    RECT client_rect = get_client_rect();
    POINT pt{x, y};
    ScreenToClient(hwnd_, &pt);
    
    // Window controls area (top-left)
    if (pt.y >= 0 && pt.y < 48 && pt.x >= 12 && pt.x < 60) {
        // Could be window control button
        // Return HTCLIENT to let controls handle it
    }
    
    // Title bar drag area
    if (pt.y >= 0 && pt.y < 48) {
        return HTCAPTION;
    }
    
    return HTCLIENT;
}

void Window::paint_title_bar_(HDC dc) {
    // Draw custom title bar with macOS-style controls
    RECT rect = get_client_rect();
    
    // Background
    HBRUSH bg = CreateSolidBrush(RGB(37, 40, 44)); // SURFACE color
    FillRect(dc, &rect, bg);
    DeleteObject(bg);
    
    // Title
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(232, 234, 237)); // TEXT_PRIMARY
    RECT text_rect = rect;
    text_rect.left = 60;
    text_rect.bottom = 48;
    DrawText(dc, config_.title.data(), -1, &text_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

void Window::handle_mouse_event_(UINT msg, int x, int y) {
    RECT client_rect = get_client_rect();
    macos_window_controls::Rect bounds{0, 0, 
        static_cast<float>(client_rect.right), 
        static_cast<float>(48)};
    
    int event_type = 0;
    switch (msg) {
        case WM_MOUSEMOVE: event_type = 0; break;
        case WM_LBUTTONDOWN: event_type = 2; break;
        case WM_LBUTTONUP: event_type = 3; break;
    }
    
    // Forward to window controls
    window_controls_.handleMouseEvent(event_type, 
        static_cast<float>(x), static_cast<float>(y), bounds);
}

LRESULT CALLBACK Window::window_proc_(HWND hwnd, UINT msg, 
                                     WPARAM wparam, LPARAM lparam) {
    Window* window = reinterpret_cast<Window*>(
        GetWindowLongPtr(hwnd, GWLP_USERDATA)
    );
    
    if (!window) {
        if (msg == WM_NCCREATE) {
            CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lparam);
            window = static_cast<Window*>(cs->lpCreateParams);
            SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        }
        return DefWindowProc(hwnd, msg, wparam, lparam);
    }
    
    return window->window_proc(msg, wparam, lparam);
}

LRESULT Window::window_proc(UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_CLOSE:
            if (on_close) on_close();
            DestroyWindow(hwnd_);
            return 0;
            
        case WM_MINIMIZE:
            if (on_minimize) on_minimize();
            return 0;
            
        case WM_MAXIMIZE:
            if (on_maximize) on_maximize();
            return 0;
            
        case WM_RESTORE:
            if (on_restore) on_restore();
            return 0;
            
        case WM_MOVE:
            if (on_move) {
                int x = LOWORD(lparam);
                int y = HIWORD(lparam);
                on_move(x, y);
            }
            return 0;
            
        case WM_SIZE:
            if (on_resize) {
                int width = LOWORD(lparam);
                int height = HIWORD(lparam);
                on_resize(width, height);
            }
            if (wparam == SIZE_MAXIMIZED) {
                is_maximized_ = true;
            } else if (wparam == SIZE_RESTORED) {
                is_maximized_ = false;
            }
            return 0;
            
        case WM_SETFOCUS:
            if (on_focus) on_focus();
            return 0;
            
        case WM_KILLFOCUS:
            if (on_blur) on_blur();
            return 0;
            
        case WM_NCHITTEST:
            {
                int x = GET_X_LPARAM(lparam);
                int y = GET_Y_LPARAM(lparam);
                int result = hit_test_(x, y);
                return result;
            }
            
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
            {
                int x = GET_X_LPARAM(lparam);
                int y = GET_Y_LPARAM(lparam);
                handle_mouse_event_(msg, x, y);
                return 0;
            }
            
        case WM_MOUSELEAVE:
            if (on_mouse_leave) on_mouse_leave();
            return 0;
            
        case WM_PAINT:
            if (on_paint) {
                PAINTSTRUCT ps;
                BeginPaint(hwnd_, &ps);
                paint_title_bar_(ps.hdc);
                on_paint();
                EndPaint(hwnd_, &ps);
            }
            return 0;
    }
    
    return DefWindowProc(hwnd_, msg, wparam, lparam);
}

} // namespace veil::platform::windows
