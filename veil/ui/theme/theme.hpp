// Veil - Theme System
// Telegram-level customization

#ifndef VEIL_UI_THEME_THEME_HPP
#define VEIL_UI_THEME_THEME_HPP

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace veil::ui::theme {

// ============================================================================
// Color Types
// ============================================================================

struct Color {
    uint8_t r, g, b, a;
    
    constexpr Color(uint8_t R = 0, uint8_t G = 0, uint8_t B = 0, uint8_t A = 255) noexcept
        : r(R), g(G), b(B), a(A) {}
    
    static Color from_hex(std::string_view hex);
    std::string to_hex() const;
    
    Color with_alpha(uint8_t new_alpha) const;
    Color lerp(const Color& other, float t) const;
    
    bool operator==(const Color& other) const {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }
};

// ============================================================================
// Gradient
// ============================================================================

struct Gradient {
    enum class Type {
        LINEAR,
        RADIAL,
        CONICAL,
    };
    
    Type type = Type::LINEAR;
    float angle = 0.0f;  // degrees for linear/conical
    std::vector<Color> colors;
    std::vector<float> stops;  // 0.0 to 1.0
    
    Color sample(float t) const;
};

// ============================================================================
// Background
// ============================================================================

struct Background {
    enum class Type {
        SOLID,
        GRADIENT,
        IMAGE,
    };
    
    Type type = Type::SOLID;
    Color solid_color;
    Gradient gradient;
    std::string image_path;
    float image_opacity = 1.0f;
    bool tile = false;
};

// ============================================================================
// Typography Theme
// ============================================================================

struct TypographyTheme {
    std::string font_family = "Inter";
    float font_size_xs = 11.0f;
    float font_size_sm = 12.0f;
    float font_size_md = 14.0f;
    float font_size_lg = 16.0f;
    float font_size_xl = 20.0f;
    float font_size_2xl = 24.0f;
    
    int font_weight_regular = 400;
    int font_weight_medium = 500;
    int font_weight_semibold = 600;
    int font_weight_bold = 700;
    
    float line_height_tight = 1.2f;
    float line_height_normal = 1.5f;
    float line_height_relaxed = 1.75f;
    
    // Letter spacing
    float letter_spacing_tight = -0.02f;
    float letter_spacing_normal = 0.0f;
    float letter_spacing_wide = 0.02f;
};

// ============================================================================
// Component Theme
// ============================================================================

struct ComponentTheme {
    // Button
    struct {
        Color background = Color::from_hex("#8AB4F8");
        Color text = Color::from_hex("#1E2124");
        Color hover = Color::from_hex("#A6C5FF");
        Color active = Color::from_hex("#6B9AFF");
        Color disabled_bg = Color::from_hex("#3C4043");
        Color disabled_text = Color::from_hex("#5F6368");
        float border_radius = 8.0f;
        float height = 40.0f;
    } button;
    
    // Input
    struct {
        Color background = Color::from_hex("#25282C");
        Color text = Color::from_hex("#E8EAED");
        Color placeholder = Color::from_hex("#5F6368");
        Color border = Color::from_hex("#3C4043");
        Color border_focus = Color::from_hex("#8AB4F8");
        Color error = Color::from_hex("#F28B82");
        float border_radius = 8.0f;
        float height = 40.0f;
    } input;
    
    // Message bubble
    struct {
        Color outgoing_bg = Color::from_hex("#2E5C8A");
        Color outgoing_text = Color::from_hex("#E8EAED");
        Color incoming_bg = Color::from_hex("#25282C");
        Color incoming_text = Color::from_hex("#E8EAED");
        float border_radius = 16.0f;
        float max_width = 0.7f;  // percentage of container
    } message_bubble;
    
    // Chat list item
    struct {
        Color background = Color::from_hex("#1E2124");
        Color background_hover = Color::from_hex("#2D3136");
        Color background_active = Color::from_hex("#3C4043");
        Color text_primary = Color::from_hex("#E8EAED");
        Color text_secondary = Color::from_hex("#9AA0A6");
        Color unread_badge = Color::from_hex("#8AB4F8");
        float height = 72.0f;
    } chat_item;
    
    // Window controls
    struct {
        Color close = Color::from_hex("#FF5F57");
        Color minimize = Color::from_hex("#FEBC2E");
        Color maximize = Color::from_hex("#28C840");
        Color hover = Color::from_hex("#FFFFFF");
        float size = 14.0f;
        float spacing = 8.0f;
    } window_controls;
};

// ============================================================================
// Animation Theme
// ============================================================================

struct AnimationTheme {
    float duration_fast = 100.0f;   // ms
    float duration_normal = 200.0f; // ms
    float duration_slow = 300.0f;  // ms
    
    // Easing curves (bezier)
    std::array<float, 4> ease_out = {0.0f, 0.0f, 0.2f, 1.0f};
    std::array<float, 4> ease_in = {0.4f, 0.0f, 1.0f, 1.0f};
    std::array<float, 4> ease_in_out = {0.4f, 0.0f, 0.2f, 1.0f};
    std::array<float, 4> spring = {0.175f, 0.885f, 0.32f, 1.275f};
    
    // Specific animations
    float message_appear_duration = 200.0f;
    float typing_indicator_duration = 150.0f;
    float swipe_delete_duration = 200.0f;
    float modal_appear_duration = 250.0f;
};

// ============================================================================
// Complete Theme
// ============================================================================

struct Theme {
    std::string name;
    std::string author;
    uint32_t version = 1;
    
    // Backgrounds
    Background background;
    Background chat_background;
    Background header_background;
    
    // Colors
    Color text_primary;
    Color text_secondary;
    Color text_muted;
    Color accent;
    Color accent_text;
    Color success;
    Color warning;
    Color error;
    Color online;
    Color offline;
    Color typing;
    
    // Borders
    Color border;
    Color border_subtle;
    
    // Component theme
    ComponentTheme components;
    
    // Typography
    TypographyTheme typography;
    
    // Animations
    AnimationTheme animations;
    
    // Per-chat overrides
    std::unordered_map<std::string, std::optional<Background>> chat_backgrounds;
};

// ============================================================================
// Theme Manager
// ============================================================================

class ThemeManager {
public:
    ThemeManager();
    
    // Get current theme
    const Theme& current_theme() const { return *current_theme_; }
    
    // Set theme
    void set_theme(std::string_view theme_name);
    
    // Load custom theme
    Result<void> load_theme(const Theme& theme);
    
    // Load theme from JSON
    Result<void> load_from_json(std::string_view json);
    
    // Export theme to JSON
    std::string export_to_json() const;
    
    // Get built-in themes
    std::vector<std::string> get_builtin_theme_names() const;
    
    // Apply theme
    void apply_theme();
    
    // Per-chat theme
    void set_chat_background(std::string_view chat_id, const std::optional<Background>& bg);
    std::optional<Background> get_chat_background(std::string_view chat_id) const;
    
    // Dark/Light mode
    void set_dark_mode(bool dark);
    [[nodiscard]] bool is_dark_mode() const { return dark_mode_; }
    
private:
    Theme default_dark_theme_;
    Theme default_light_theme_;
    Theme* current_theme_ = nullptr;
    std::unordered_map<std::string, Theme> custom_themes_;
    std::unordered_map<std::string, std::optional<Background>> chat_backgrounds_;
    bool dark_mode_ = true;
    
    void initialize_builtin_themes();
};

// ============================================================================
// Built-in Themes
// ============================================================================

namespace themes {

const Theme& veil_dark();
const Theme& veil_light();
const Theme& ocean_dark();
const Theme& forest_dark();
const Theme& sunset_dark();
const Theme& midnight_dark();

} // namespace themes

} // namespace veil::ui::theme

#endif // VEIL_UI_THEME_THEME_HPP
