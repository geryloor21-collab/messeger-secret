// Veil - Registration Screen
// Copyright (C) 2024 Veil Contributors

#ifndef VEIL_APP_SCREENS_REGISTRATION_SCREEN_HPP
#define VEIL_APP_SCREENS_REGISTRATION_SCREEN_HPP

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "../../ui/components/macos_window_controls.hpp"
#include "../../core/account.hpp"

namespace veil::app::screens {

// ============================================================================
// Registration Screen State Machine (7 levels of logic)
// ============================================================================

namespace registration_logic {

// Level 1: Basic Function
struct RegistrationState {
    enum class Step {
        USERNAME,
        PASSWORD,
        RECOVERY_PHRASE_DISPLAY,
        RECOVERY_PHRASE_CONFIRM,
        TOR_INITIALIZATION,
        COMPLETE,
    };
    
    Step current_step = Step::USERNAME;
    
    // Validation state
    bool username_valid = false;
    bool password_valid = false;
    bool recovery_confirmed = false;
    bool tor_initialized = false;
    
    // Error state
    std::optional<std::string> error_message;
};

// Level 2: Edge Cases
enum class RegistrationEdgeCase {
    USERNAME_TOO_SHORT,
    USERNAME_TOO_LONG,
    USERNAME_INVALID_CHARS,
    USERNAME_TAKEN,
    PASSWORD_TOO_SHORT,
    PASSWORD_TOO_WEAK,
    PASSWORD_MISMATCH,
    RECOVERY_PHRASE_MISMATCH,
    NETWORK_ERROR,
    TOR_CONNECTION_FAILED,
    ONION_SERVICE_FAILED,
    STORAGE_ERROR,
    SESSION_TIMEOUT,
    APP_IN_BACKGROUND,
    LOW_BATTERY,
};

struct EdgeCaseHandler {
    RegistrationEdgeCase case_type;
    std::string user_message;
    bool can_retry;
    bool can_go_back;
    std::function<void()> recovery_action;
};

// Level 3: State Machine
class RegistrationStateMachine {
public:
    void transition_to(RegistrationState::Step next_step);
    void handle_event(const UIEvent& event);
    bool can_transition_to(RegistrationState::Step step) const;
    
private:
    RegistrationState state_;
    std::vector<RegistrationState::Step> history_;
};

// Level 4: Concurrency
struct AsyncOperation {
    bool in_progress = false;
    float progress = 0.0f;
    std::string status_message;
    std::function<void()> cancel;
};

// Level 5: Security
struct SecurityState {
    bool password_hidden = true;
    bool recovery_hidden = true;
    int max_attempts = 3;
    int attempts_remaining = 3;
    std::chrono::seconds lockout_duration = std::chrono::minutes(5);
};

// Level 6: Performance
struct RenderOptimization {
    bool animations_enabled = true;
    int target_fps = 120;
    bool lazy_load_assets = true;
};

// Level 7: UX Polish
struct UXState {
    bool show_tooltips = true;
    bool show_hints = true;
    int current_hint_index = 0;
    std::vector<std::string> available_hints;
};

} // namespace registration_logic

// ============================================================================
// Registration Screen UI Components
// ============================================================================

class RegistrationScreen {
public:
    RegistrationScreen();
    ~RegistrationScreen();
    
    // Screen lifecycle
    void show();
    void hide();
    bool is_visible() const;
    
    // Render
    void render(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    
    // Handle events
    bool handle_event(const UIEvent& event, const ui::macos_window_controls::Rect& bounds);
    
    // Get result
    std::unique_ptr<veil::account::Account> get_account();
    
private:
    // State
    registration_logic::RegistrationState state_;
    registration_logic::EdgeCaseHandler current_handler_;
    registration_logic::SecurityState security_state_;
    registration_logic::RenderOptimization render_opt_;
    registration_logic::UXState ux_state_;
    
    // UI Components
    struct {
        ui::components::Input username_input;
        ui::components::Input password_input;
        ui::components::Input confirm_password_input;
        ui::components::Button next_button;
        ui::components::Button back_button;
        ui::components::Button generate_phrase_button;
        ui::components::Button confirm_phrase_button;
        ui::components::Button copy_phrase_button;
        
        // Recovery phrase display (word by word)
        std::vector<ui::components::Button> phrase_words;
        
        // Progress indicator
        float progress = 0.0f;
        
        // Tor status
        std::string tor_status_text = "Initializing Tor...";
        bool tor_connected = false;
    } ui_;
    
    // Flow controller
    std::unique_ptr<veil::account::RegistrationFlow> flow_;
    
    // Current account (after registration)
    std::unique_ptr<veil::account::Account> registered_account_;
    
    // Methods
    void update_ui_for_step();
    void validate_username();
    void validate_password();
    void handle_next_click();
    void handle_back_click();
    void generate_and_display_phrase();
    void confirm_phrase();
    void copy_phrase_to_clipboard();
    void initialize_tor();
    void complete_registration();
    
    // Rendering
    void render_username_step(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    void render_password_step(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    void render_phrase_display_step(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    void render_phrase_confirm_step(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    void render_tor_init_step(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    void render_progress(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    void render_error(ui::macos_window_controls::GPUContext& ctx, const ui::macos_window_controls::Rect& bounds);
    
    // Layout helpers
    ui::macos_window_controls::Rect get_content_bounds(const ui::macos_window_controls::Rect& bounds);
    ui::macos_window_controls::Rect get_input_bounds(const ui::macos_window_controls::Rect& bounds, int index);
    ui::macos_window_controls::Rect get_button_bounds(const ui::macos_window_controls::Rect& bounds, const std::string& button_id);
};

// ============================================================================
// UI Event
// ============================================================================

struct UIEvent {
    enum class Type {
        MOUSE_MOVE,
        MOUSE_DOWN,
        MOUSE_UP,
        MOUSE_ENTER,
        MOUSE_EXIT,
        KEY_DOWN,
        KEY_UP,
        TEXT_INPUT,
        FOCUS_IN,
        FOCUS_OUT,
        SCROLL,
    };
    
    Type type;
    float x, y;
    int key_code = 0;
    std::string text;
};

} // namespace veil::app::screens

#endif // VEIL_APP_SCREENS_REGISTRATION_SCREEN_HPP
