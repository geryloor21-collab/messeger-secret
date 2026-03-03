// Veil - Decentralized Anonymous Messenger
// Copyright (C) 2024 Veil Contributors
// 
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

#ifndef VEIL_UI_COMPONENTS_MACOS_WINDOW_CONTROLS_HPP
#define VEIL_UI_COMPONENTS_MACOS_WINDOW_CONTROLS_HPP

#include <array>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string_view>
#include <type_traits>

namespace veil::ui {

// ============================================================================
// Color Palette - Section 3.1
// ============================================================================

struct Color {
    uint8_t r, g, b, a;
    
    constexpr Color(uint8_t R = 0, uint8_t G = 0, uint8_t B = 0, uint8_t A = 255) noexcept
        : r(R), g(G), b(B), a(A) {}
    
    [[nodiscard]] static constexpr Color from_hex(std::string_view hex) noexcept {
        auto parse = [](char c) -> uint8_t {
            return c >= 'a' ? (c - 'a' + 10) : (c >= 'A' ? (c - 'A' + 10) : (c - '0'));
        };
        
        if (hex.size() >= 6) {
            return Color(
                static_cast<uint8_t>(parse(hex[0]) * 16 + parse(hex[1])),
                static_cast<uint8_t>(parse(hex[2]) * 16 + parse(hex[3])),
                static_cast<uint8_t>(parse(hex[4]) * 16 + parse(hex[5])),
                hex.size() >= 8 ? static_cast<uint8_t>(parse(hex[6]) * 16 + parse(hex[7])) : 255
            );
        }
        return Color{};
    }
    
    [[nodiscard]] constexpr bool operator==(const Color& other) const noexcept {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }
};

struct ColorPalette {
    // Background colors
    static constexpr Color BACKGROUND = Color::from_hex("#1E2124");
    static constexpr Color SURFACE = Color::from_hex("#25282C");
    static constexpr Color ELEVATED = Color::from_hex("#2D3136");
    
    // Text colors
    static constexpr Color TEXT_PRIMARY = Color::from_hex("#E8EAED");
    static constexpr Color TEXT_SECONDARY = Color::from_hex("#9AA0A6");
    static constexpr Color TEXT_MUTED = Color::from_hex("#5F6368");
    
    // Accents
    static constexpr Color ACCENT = Color::from_hex("#8AB4F8");
    static constexpr Color ACCENT_SUCCESS = Color::from_hex("#81C995");
    static constexpr Color ACCENT_WARNING = Color::from_hex("#FDD663");
    static constexpr Color ACCENT_ERROR = Color::from_hex("#F28B82");
    static constexpr Color ACCENT_TOR = Color::from_hex("#D69E5C");
    
    // macOS Window Controls
    static constexpr Color WINDOW_CLOSE = Color::from_hex("#FF5F57");
    static constexpr Color WINDOW_MINIMIZE = Color::from_hex("#FEBC2E");
    static constexpr Color WINDOW_MAXIMIZE = Color::from_hex("#28C840");
    static constexpr Color WINDOW_CONTROL_HOVER = Color::from_hex("#FFFFFF");
    
    static constexpr float WINDOW_CONTROL_OPACITY = 0.8f;
    static constexpr float WINDOW_CONTROL_HOVER_OPACITY = 1.0f;
    
    // Borders
    static constexpr Color BORDER = Color::from_hex("#3C4043");
    static constexpr Color BORDER_SUBTLE = Color::from_hex("#2D3136");
    
    // States
    static constexpr Color SELECTION = Color::from_hex("#2E5C8A");
    static constexpr Color HOVER = Color::from_hex("#3C4043");
    static constexpr Color FOCUS = Color::from_hex("#8AB4F8");
};

// ============================================================================
// Typography - Section 3.4
// ============================================================================

struct Typography {
    static constexpr std::string_view FAMILY_PRIMARY = "Inter";
    static constexpr std::string_view FAMILY_MONO = "JetBrains Mono";
    
    static constexpr float SIZE_XS = 11.0f;
    static constexpr float SIZE_SM = 12.0f;
    static constexpr float SIZE_MD = 13.0f;
    static constexpr float SIZE_LG = 16.0f;
    static constexpr float SIZE_XL = 20.0f;
    static constexpr float SIZE_2XL = 24.0f;
    
    static constexpr int WEIGHT_REGULAR = 400;
    static constexpr int WEIGHT_MEDIUM = 500;
    static constexpr int WEIGHT_SEMIBOLD = 600;
    static constexpr int WEIGHT_BOLD = 700;
};

// ============================================================================
// Icon System - Section 3.4 (Lucide Icons)
// ============================================================================

struct IconSystem {
    struct Icons {
        static constexpr std::string_view MENU = "menu";
        static constexpr std::string_view SEARCH = "search";
        static constexpr std::string_view SETTINGS = "settings";
        static constexpr std::string_view SEND = "send";
        static constexpr std::string_view PAPERCLIP = "paperclip";
        static constexpr std::string_view MIC = "mic";
        static constexpr std::string_view SHIELD = "shield";
        static constexpr std::string_view LOCK = "lock";
        static constexpr std::string_view GLOBE = "globe";
        static constexpr std::string_view CHECK = "check";
        static constexpr std::string_view CHECK_CHECK = "check-check";
        
        // Window controls (displayed on hover)
        static constexpr std::string_view CLOSE_ICON = "x";
        static constexpr std::string_view MINIMIZE_ICON = "minus";
        static constexpr std::string_view MAXIMIZE_ICON = "square";
    };
};

// ============================================================================
// Animation System
// ============================================================================

struct Animation {
    std::chrono::milliseconds duration{100};
    enum class Easing { LINEAR, EASE_IN, EASE_OUT, EASE_IN_OUT } easing{Easing::EASE_OUT};
    enum class Property { OPACITY, SCALE, POSITION, COLOR } property{Property::OPACITY};
};

// ============================================================================
// MacOS Window Controls - Section 3.2 & 3.3
// ============================================================================

namespace macos_window_controls {

// Forward declaration
class GPUContext;

struct Layout {
    static constexpr float BUTTON_SIZE = 14.0f;
    static constexpr float BUTTON_GAP = 8.0f;
    static constexpr float CONTAINER_PADDING_LEFT = 12.0f;
    static constexpr float CONTAINER_PADDING_TOP = 17.0f;
    
    enum class Position { TOP_LEFT, TOP_RIGHT };
    static constexpr Position POSITION = Position::TOP_LEFT;
};

enum class ControlType : uint8_t {
    CLOSE,
    MINIMIZE,
    MAXIMIZE
};

struct ControlButton {
    ControlType type;
    Color defaultColor;
    Color hoverColor = ColorPalette::WINDOW_CONTROL_HOVER;
    Color pressedColor = Color::from_hex("#FFFFFF");
    
    float width = Layout::BUTTON_SIZE;
    float height = Layout::BUTTON_SIZE;
    float borderRadius = Layout::BUTTON_SIZE / 2.0f;
    
    bool isEnabled = true;
    bool isVisible = true;
    bool isHovered = false;
    bool isPressed = false;
    
    Animation hoverAnimation{std::chrono::milliseconds{100}, Animation::Easing::EASE_OUT, Animation::Property::OPACITY};
    Animation pressAnimation{std::chrono::milliseconds{50}, Animation::Easing::EASE_IN, Animation::Property::SCALE};
    
    std::function<void()> onClick;
    std::function<void()> onHoverEnter;
    std::function<void()> onHoverExit;
    
    // Platform-specific availability
#if defined(ANDROID) || defined(IOS)
    static constexpr bool isMaximizeAvailable = false;
#else
    static constexpr bool isMaximizeAvailable = true;
#endif
};

// GPU Context interface (platform-agnostic)
class GPUContext {
public:
    virtual ~GPUContext() = default;
    
    virtual void drawCircle(float x, float y, float radius, const Color& color, float opacity) = 0;
    virtual void drawRect(float x, float y, float width, float height, const Color& color) = 0;
    virtual void drawRoundedRect(float x, float y, float width, float height, float radius, const Color& color, float opacity) = 0;
    // Icon rendering would go here - simplified for now
    virtual void drawIcon(std::string_view iconName, float x, float y, float size, const Color& color) = 0;
};

// Rectangle bounds
struct Rect {
    float x, y, width, height;
    
    [[nodiscard]] bool contains(float px, float py) const noexcept {
        return px >= x && px <= x + width && py >= y && py <= y + height;
    }
};

class Container {
public:
    ControlButton closeBtn{
        .type = ControlType::CLOSE,
        .defaultColor = ColorPalette::WINDOW_CLOSE
    };
    
    ControlButton minimizeBtn{
        .type = ControlType::MINIMIZE,
        .defaultColor = ColorPalette::WINDOW_MINIMIZE
    };
    
    ControlButton maximizeBtn{
        .type = ControlType::MAXIMIZE,
        .defaultColor = ColorPalette::WINDOW_MAXIMIZE
    };
    
    // Default callbacks - will be connected to App in implementation
    void connectDefaultCallbacks() {
        // These will be connected to actual window management
        onCloseRequested = [](){};
        onMinimizeRequested = [](){};
        onMaximizeRequested = [](){};
    }
    
    std::function<void()> onCloseRequested;
    std::function<void()> onMinimizeRequested;
    std::function<void()> onMaximizeRequested;
    
    void render(GPUContext& ctx, const Rect& bounds) {
        float x = bounds.x + Layout::CONTAINER_PADDING_LEFT;
        float y = bounds.y + Layout::CONTAINER_PADDING_TOP;
        
        // Render each button
        renderButton(ctx, closeBtn, x, y);
        x += Layout::BUTTON_SIZE + Layout::BUTTON_GAP;
        
        renderButton(ctx, minimizeBtn, x, y);
        x += Layout::BUTTON_SIZE + Layout::BUTTON_GAP;
        
        if (maximizeBtn.isVisible && maximizeBtn.isEnabled) {
            renderButton(ctx, maximizeBtn, x, y);
        }
    }
    
    bool handleMouseEvent(int eventType, float mouseX, float mouseY, const Rect& bounds) {
        float x = bounds.x + Layout::CONTAINER_PADDING_LEFT;
        
        // Close button
        if (handleButtonEvent(closeBtn, eventType, mouseX, mouseY, x, bounds.y + Layout::CONTAINER_PADDING_TOP)) {
            return true;
        }
        x += Layout::BUTTON_SIZE + Layout::BUTTON_GAP;
        
        // Minimize button
        if (handleButtonEvent(minimizeBtn, eventType, mouseX, mouseY, x, bounds.y + Layout::CONTAINER_PADDING_TOP)) {
            return true;
        }
        x += Layout::BUTTON_SIZE + Layout::BUTTON_GAP;
        
        // Maximize button
        if (maximizeBtn.isVisible && maximizeBtn.isEnabled) {
            if (handleButtonEvent(maximizeBtn, eventType, mouseX, mouseY, x, bounds.y + Layout::CONTAINER_PADDING_TOP)) {
                return true;
            }
        }
        
        return false;
    }
    
private:
    void renderButton(GPUContext& ctx, ControlButton& btn, float x, float y) {
        if (!btn.isVisible || !btn.isEnabled) return;
        
        float opacity = btn.isHovered ? 
            ColorPalette::WINDOW_CONTROL_HOVER_OPACITY : 
            ColorPalette::WINDOW_CONTROL_OPACITY;
        
        Color renderColor = btn.isHovered ? btn.hoverColor : btn.defaultColor;
        
        // Draw circle background
        ctx.drawCircle(x + btn.width / 2.0f, y + btn.height / 2.0f, 
                      btn.width / 2.0f, renderColor, opacity);
        
        // Draw icon on hover (X, _, □)
        if (btn.isHovered) {
            ctx.drawIcon(getIconForType(btn.type), x, y, btn.width, Color::from_hex("#1E2124"));
        }
    }
    
    bool handleButtonEvent(ControlButton& btn, int eventType, float mouseX, float mouseY, float x, float y) {
        if (!btn.isVisible || !btn.isEnabled) return false;
        
        Rect btnBounds{x, y, btn.width, btn.height};
        
        if (!btnBounds.contains(mouseX, mouseY)) {
            if (btn.isHovered) {
                btn.isHovered = false;
                if (btn.onHoverExit) btn.onHoverExit();
            }
            return false;
        }
        
        switch (eventType) {
            case 0: // MOUSE_ENTER
                if (!btn.isHovered) {
                    btn.isHovered = true;
                    if (btn.onHoverEnter) btn.onHoverEnter();
                }
                return true;
                
            case 1: // MOUSE_EXIT
                if (btn.isHovered) {
                    btn.isHovered = false;
                    if (btn.onHoverExit) btn.onHoverExit();
                }
                return true;
                
            case 2: // MOUSE_DOWN
                btn.isPressed = true;
                return true;
                
            case 3: // MOUSE_UP
                if (btn.isPressed) {
                    btn.isPressed = false;
                    if (btn.onClick) btn.onClick();
                }
                return true;
                
            default:
                return false;
        }
    }
    
    static std::string_view getIconForType(ControlType type) {
        switch (type) {
            case ControlType::CLOSE: return IconSystem::Icons::CLOSE_ICON;
            case ControlType::MINIMIZE: return IconSystem::Icons::MINIMIZE_ICON;
            case ControlType::MAXIMIZE: return IconSystem::Icons::MAXIMIZE_ICON;
            default: return "";
        }
    }
};

} // namespace macos_window_controls

// ============================================================================
// Window Header - Section 3.3
// ============================================================================

struct WindowHeader {
    static constexpr float HEIGHT = 48.0f;
    static constexpr Color BACKGROUND = ColorPalette::SURFACE;
    static constexpr Color BORDER_BOTTOM = ColorPalette::BORDER;
    
    macos_window_controls::Container windowControls;
    
    // Menu button
    struct MenuButton {
        std::string_view icon = IconSystem::Icons::MENU;
        float width = 32.0f;
        float height = 32.0f;
        enum class Variant { GHOST, PRIMARY } variant = Variant::GHOST;
        std::string_view tooltip = "Menu";
        std::function<void()> onClick;
    } menuButton;
    
    // App title
    struct AppTitle {
        std::string_view text = "Veil";
        std::string_view font = Typography::FAMILY_PRIMARY;
        int fontWeight = Typography::WEIGHT_SEMIBOLD;
        float fontSize = 16.0f;
        Color textColor = ColorPalette::TEXT_PRIMARY;
    } appTitle;
    
    // Tor status indicator
    struct TorIndicator {
        std::string_view icon = IconSystem::Icons::GLOBE;
        Color indicatorColor = ColorPalette::ACCENT_TOR;
        std::string_view tooltip = "Encrypted via Tor";
        bool isConnected = true;
    } torIndicator;
    
    // Settings button
    struct SettingsButton {
        std::string_view icon = IconSystem::Icons::SETTINGS;
        float width = 32.0f;
        float height = 32.0f;
        enum class Variant { GHOST, PRIMARY } variant = Variant::GHOST;
        std::string_view tooltip = "Settings";
        std::function<void()> onClick;
    } settingsButton;
    
    void render(GPUContext& ctx, const macos_window_controls::Rect& bounds) {
        // Background
        ctx.drawRect(bounds.x, bounds.y, bounds.width, bounds.height, BACKGROUND);
        
        // Bottom border
        ctx.drawRect(bounds.x, bounds.y + HEIGHT - 1.0f, bounds.width, 1.0f, BORDER_BOTTOM);
        
        // Window controls (left side)
        windowControls.render(ctx, bounds);
        
        // Left section: menu + title
        float leftX = bounds.x + macos_window_controls::Layout::CONTAINER_PADDING_LEFT 
                    + 3.0f * (macos_window_controls::Layout::BUTTON_SIZE 
                    + macos_window_controls::Layout::BUTTON_GAP) + 20.0f;
        
        // Menu button
        ctx.drawIcon(menuButton.icon, leftX + 8, bounds.y + 8, 16, ColorPalette::TEXT_PRIMARY);
        
        // App title
        // (Would render text here - simplified)
        
        // Right section: Tor indicator + settings
        float rightX = bounds.x + bounds.width - 80.0f;
        ctx.drawIcon(torIndicator.icon, rightX, bounds.y + 14, 20, torIndicator.indicatorColor);
        ctx.drawIcon(settingsButton.icon, rightX + 40, bounds.y + 8, 16, ColorPalette::TEXT_PRIMARY);
    }
    
    bool handleEvent(int eventType, float mouseX, float mouseY, const macos_window_controls::Rect& bounds) {
        // First try window controls (they have priority)
        if (windowControls.handleMouseEvent(eventType, mouseX, mouseY, bounds)) {
            return true;
        }
        
        // Then check other elements
        // ... (simplified)
        
        return false;
    }
};

// ============================================================================
// Base UI Components - Section 8.1
// ============================================================================

namespace components {

struct Button {
    std::string text;
    std::string_view icon;
    float width = 40.0f;
    float height = 40.0f;
    Color background = ColorPalette::ACCENT;
    Color textColor = ColorPalette::TEXT_PRIMARY;
    float borderRadius = 8.0f;
    Animation hoverAnimation{std::chrono::milliseconds{100}, Animation::Easing::EASE_OUT, Animation::Property::OPACITY};
    bool isEnabled = true;
    bool isHovered = false;
    bool isPressed = false;
    std::function<void()> onClick;
};

struct Input {
    std::string placeholder;
    std::string value;
    float width = 200.0f;
    float height = 40.0f;
    Color background = ColorPalette::SURFACE;
    Color textColor = ColorPalette::TEXT_PRIMARY;
    Color placeholderColor = ColorPalette::TEXT_MUTED;
    float borderRadius = 8.0f;
    bool isFocused = false;
    bool isPassword = false;
    std::function<void(std::string_view)> onChange;
};

struct MessageBubble {
    std::string text;
    bool isOwn;
    Color background;
    float borderRadius = 12.0f;
    bool isDelivered = false;
    bool isRead = false;
    
    static MessageBubble create(bool own) {
        return MessageBubble{
            .isOwn = own,
            .background = own ? ColorPalette::SELECTION : ColorPalette::SURFACE
        };
    }
};

} // namespace components

// ============================================================================
// Theme System - Section 4
// ============================================================================

namespace theme {

struct Theme {
    std::string name;
    Color background = ColorPalette::BACKGROUND;
    Color surface = ColorPalette::SURFACE;
    Color elevated = ColorPalette::ELEVATED;
    Color accent = ColorPalette::ACCENT;
    Color textPrimary = ColorPalette::TEXT_PRIMARY;
    Color textSecondary = ColorPalette::TEXT_SECONDARY;
    // Gradient support, wallpaper, per-chat settings would go here
};

struct ThemeManager {
    static Theme getDefault() {
        return Theme{
            .name = "Veil Dark",
            .background = ColorPalette::BACKGROUND,
            .surface = ColorPalette::SURFACE,
            .elevated = ColorPalette::ELEVATED,
            .accent = ColorPalette::ACCENT,
            .textPrimary = ColorPalette::TEXT_PRIMARY,
            .textSecondary = ColorPalette::TEXT_SECONDARY
        };
    }
    
    // Export/import, per-chat customization, P2P distribution would go here
};

} // namespace theme

} // namespace veil::ui

#endif // VEIL_UI_COMPONENTS_MACOS_WINDOW_CONTROLS_HPP
