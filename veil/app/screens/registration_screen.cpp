// Registration Screen Implementation
// Veil - 7-level logic registration

#include "registration_screen.hpp"
#include <chrono>

namespace veil::app::screens {

// ============================================================================
// Registration Screen Implementation
// ============================================================================

RegistrationScreen::RegistrationScreen() {
    // Initialize flow
    flow_ = std::make_unique<account::RegistrationFlow>();
    
    // Initialize UI components
    ui_.username_input = components::Input{
        .placeholder = "Enter username (5-32 chars)"
    };
    
    ui_.password_input = components::Input{
        .placeholder = "Create password (min 12 chars)",
        .isPassword = true
    };
    
    ui_.confirm_password_input = components::Input{
        .placeholder = "Confirm password",
        .isPassword = true
    };
    
    ui_.next_button = components::Button{
        .text = "Next"
    };
    
    ui_.back_button = components::Button{
        .text = "Back"
    };
    
    ui_.generate_phrase_button = components::Button{
        .text = "Generate Recovery Phrase"
    };
    
    ui_.confirm_phrase_button = components::Button{
        .text = "I've Written It Down"
    };
    
    ui_.copy_phrase_button = components::Button{
        .text = "Copy to Clipboard"
    };
    
    update_ui_for_step();
}

RegistrationScreen::~RegistrationScreen() = default;

void RegistrationScreen::show() {
    state_.current_step = registration_logic::RegistrationState::Step::USERNAME;
    update_ui_for_step();
}

void RegistrationScreen::hide() {
    // Cleanup
}

bool RegistrationScreen::is_visible() const {
    return true;
}

void RegistrationScreen::render(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    // Get content bounds
    auto content = get_content_bounds(bounds);
    
    switch (state_.current_step) {
        case registration_logic::RegistrationState::Step::USERNAME:
            render_username_step(ctx, content);
            break;
        case registration_logic::RegistrationState::Step::PASSWORD:
            render_password_step(ctx, content);
            break;
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY:
            render_phrase_display_step(ctx, content);
            break;
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_CONFIRM:
            render_phrase_confirm_step(ctx, content);
            break;
        case registration_logic::RegistrationState::Step::TOR_INITIALIZATION:
            render_tor_init_step(ctx, content);
            break;
        case registration_logic::RegistrationState::Step::COMPLETE:
            break;
    }
    
    // Render progress bar
    render_progress(ctx, bounds);
    
    // Render error if any
    if (state_.error_message) {
        render_error(ctx, bounds);
    }
}

bool RegistrationScreen::handle_event(
    const UIEvent& event,
    const ui::macos_window_controls::Rect& bounds
) {
    // Handle events for current step
    switch (state_.current_step) {
        case registration_logic::RegistrationState::Step::USERNAME:
            if (event.type == UIEvent::Type::TEXT_INPUT) {
                ui_.username_input.value = event.text;
                validate_username();
            }
            break;
            
        case registration_logic::RegistrationState::Step::PASSWORD:
            if (event.type == UIEvent::Type::TEXT_INPUT) {
                if (event.key_code == 0) { // username
                    ui_.password_input.value = event.text;
                } else if (event.key_code == 1) { // confirm
                    ui_.confirm_password_input.value = event.text;
                }
                validate_password();
            }
            break;
            
        default:
            break;
    }
    
    return false;
}

std::unique_ptr<veil::account::Account> RegistrationScreen::get_account() {
    return std::move(registered_account_);
}

void RegistrationScreen::update_ui_for_step() {
    switch (state_.current_step) {
        case registration_logic::RegistrationState::Step::USERNAME:
            ui_.next_button.isEnabled = false;
            ui_.back_button.isEnabled = false;
            break;
            
        case registration_logic::RegistrationState::Step::PASSWORD:
            ui_.back_button.isEnabled = true;
            break;
            
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY:
            ui_.next_button.isEnabled = true;
            ui_.next_button.text = "I've Written It Down";
            break;
            
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_CONFIRM:
            ui_.next_button.text = "Continue";
            break;
            
        case registration_logic::RegistrationState::Step::TOR_INITIALIZATION:
            ui_.next_button.isEnabled = false;
            ui_.back_button.isEnabled = false;
            break;
            
        case registration_logic::RegistrationState::Step::COMPLETE:
            break;
    }
}

void RegistrationScreen::validate_username() {
    auto username = account::Username::create(ui_.username_input.value);
    if (username) {
        state_.username_valid = true;
        state_.error_message.reset();
        ui_.next_button.isEnabled = true;
    } else {
        state_.username_valid = false;
        switch (username.error()) {
            case account::AccountError::USERNAME_TOO_SHORT:
                state_.error_message = "Username must be at least 5 characters";
                break;
            case account::AccountError::USERNAME_TOO_LONG:
                state_.error_message = "Username must be at most 32 characters";
                break;
            case account::AccountError::USERNAME_INVALID_CHARACTERS:
                state_.error_message = "Username can only contain letters, numbers, and underscores";
                break;
            default:
                state_.error_message = "Invalid username";
                break;
        }
        ui_.next_button.isEnabled = false;
    }
}

void RegistrationScreen::validate_password() {
    auto strength = account::PasswordStrength::evaluate(ui_.password_input.value);
    
    if (ui_.password_input.value != ui_.confirm_password_input.value) {
        state_.error_message = "Passwords do not match";
        state_.password_valid = false;
        ui_.next_button.isEnabled = false;
    } else if (strength.level == account::PasswordStrength::Level::VERY_WEAK ||
               strength.level == account::PasswordStrength::Level::WEAK) {
        state_.error_message = "Password is too weak";
        state_.password_valid = false;
        ui_.next_button.isEnabled = false;
    } else {
        state_.error_message.reset();
        state_.password_valid = true;
        ui_.next_button.isEnabled = true;
    }
}

void RegistrationScreen::handle_next_click() {
    switch (state_.current_step) {
        case registration_logic::RegistrationState::Step::USERNAME:
            if (state_.username_valid) {
                state_.current_step = registration_logic::RegistrationState::Step::PASSWORD;
                update_ui_for_step();
            }
            break;
            
        case registration_logic::RegistrationState::Step::PASSWORD:
            if (state_.password_valid) {
                generate_and_display_phrase();
            }
            break;
            
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY:
            state_.current_step = registration_logic::RegistrationState::Step::RECOVERY_PHRASE_CONFIRM;
            update_ui_for_step();
            break;
            
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_CONFIRM:
            if (state_.recovery_confirmed) {
                initialize_tor();
            }
            break;
            
        case registration_logic::RegistrationState::Step::TOR_INITIALIZATION:
            if (state_.tor_initialized) {
                complete_registration();
            }
            break;
            
        default:
            break;
    }
}

void RegistrationScreen::handle_back_click() {
    switch (state_.current_step) {
        case registration_logic::RegistrationState::Step::PASSWORD:
            state_.current_step = registration_logic::RegistrationState::Step::USERNAME;
            break;
            
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY:
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_CONFIRM:
            state_.current_step = registration_logic::RegistrationState::Step::PASSWORD;
            break;
            
        case registration_logic::RegistrationState::Step::TOR_INITIALIZATION:
            state_.current_step = registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY;
            break;
            
        default:
            break;
    }
    
    update_ui_for_step();
}

void RegistrationScreen::generate_and_display_phrase() {
    auto phrase = account::MnemonicPhrase::generate();
    recovery_phrase_ = phrase;
    
    state_.current_step = registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY;
    update_ui_for_step();
}

void RegistrationScreen::confirm_phrase() {
    state_.recovery_confirmed = true;
}

void RegistrationScreen::copy_phrase_to_clipboard() {
    if (recovery_phrase_) {
        // Copy to clipboard
        // In real implementation: use clipboard API
    }
}

void RegistrationScreen::initialize_tor() {
    state_.current_step = registration_logic::RegistrationState::Step::TOR_INITIALIZATION;
    ui_.tor_status_text = "Connecting to Tor network...";
    update_ui_for_step();
    
    // In real implementation: start Tor service
    // For now: simulate completion
    state_.tor_initialized = true;
    ui_.tor_connected = true;
    ui_.tor_status_text = "Connected to Tor!";
    
    complete_registration();
}

void RegistrationScreen::complete_registration() {
    // Create account
    auto username = account::Username::create(ui_.username_input.value);
    
    account::MasterKey master_key;
    if (recovery_phrase_) {
        auto key_result = account::MasterKey::derive(*recovery_phrase_, ui_.password_input.value);
        if (key_result) {
            master_key = *key_result;
        }
    }
    
    registered_account_ = std::make_unique<account::Account>();
    registered_account_->profile.username = *username;
    registered_account_->master_key = master_key;
    registered_account_->recovery_phrase = *recovery_phrase_;
    registered_account_->created_at = std::time(nullptr);
    registered_account_->last_login = std::time(nullptr);
    
    state_.current_step = registration_logic::RegistrationState::Step::COMPLETE;
}

// ============================================================================
// Rendering Methods
// ============================================================================

void RegistrationScreen::render_username_step(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    float y = bounds.y + 80;
    
    // Title
    // (Text rendering would go here)
    
    // Username input
    auto input_bounds = get_input_bounds(bounds, 0);
    ctx.drawRoundedRect(input_bounds.x, input_bounds.y, 
                       input_bounds.width, input_bounds.height, 
                       8, ui::components::Input{}.background, 1.0f);
    
    // Next button
    auto btn_bounds = get_button_bounds(bounds, "next");
    ctx.drawRoundedRect(btn_bounds.x, btn_bounds.y,
                       btn_bounds.width, btn_bounds.height,
                       8, ui::ColorPalette::ACCENT, 1.0f);
}

void RegistrationScreen::render_password_step(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    // Password and confirm password inputs
    auto input1 = get_input_bounds(bounds, 0);
    auto input2 = get_input_bounds(bounds, 1);
    
    ctx.drawRoundedRect(input1.x, input1.y, input1.width, input1.height, 8,
                       ui::ColorPalette::SURFACE, 1.0f);
    ctx.drawRoundedRect(input2.x, input2.y, input2.width, input2.height, 8,
                       ui::ColorPalette::SURFACE, 1.0f);
}

void RegistrationScreen::render_phrase_display_step(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    // Display 12-word phrase in grid
    if (!recovery_phrase_) return;
    
    float y = bounds.y + 80;
    float x = bounds.x + 40;
    float word_width = (bounds.width - 80) / 3;
    
    for (int i = 0; i < 12; ++i) {
        int col = i % 3;
        int row = i / 3;
        
        float wx = x + col * word_width;
        float wy = y + row * 60;
        
        // Word background
        ctx.drawRoundedRect(wx, wy, word_width - 10, 50, 8,
                           ui::ColorPalette::ELEVATED, 1.0f);
        
        // Word number
        // Word text
    }
}

void RegistrationScreen::render_phrase_confirm_step(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    // Confirmation UI
    auto input_bounds = get_input_bounds(bounds, 0);
    ctx.drawRoundedRect(input_bounds.x, input_bounds.y,
                       input_bounds.width, input_bounds.height, 8,
                       ui::ColorPalette::SURFACE, 1.0f);
}

void RegistrationScreen::render_tor_init_step(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    // Tor connection status
    float y = bounds.y + bounds.height / 2;
    float x = bounds.x + bounds.width / 2;
    
    // Status icon (loading or check)
    ctx.drawCircle(x, y - 30, 20, ui::ColorPalette::ACCENT_TOR, 1.0f);
    
    // Status text
    // (Text rendering)
}

void RegistrationScreen::render_progress(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    // Calculate progress
    float progress_value = 0.0f;
    switch (state_.current_step) {
        case registration_logic::RegistrationState::Step::USERNAME:
            progress_value = 0.1f;
            break;
        case registration_logic::RegistrationState::Step::PASSWORD:
            progress_value = 0.3f;
            break;
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_DISPLAY:
            progress_value = 0.5f;
            break;
        case registration_logic::RegistrationState::Step::RECOVERY_PHRASE_CONFIRM:
            progress_value = 0.7f;
            break;
        case registration_logic::RegistrationState::Step::TOR_INITIALIZATION:
            progress_value = 0.9f;
            break;
        case registration_logic::RegistrationState::Step::COMPLETE:
            progress_value = 1.0f;
            break;
    }
    
    // Draw progress bar
    float bar_height = 4;
    float bar_y = bounds.y + bounds.height - 20;
    
    // Background
    ctx.drawRect(bounds.x + 20, bar_y, bounds.width - 40, bar_height,
                ui::ColorPalette::BORDER);
    
    // Progress
    ctx.drawRect(bounds.x + 20, bar_y, (bounds.width - 40) * progress_value, bar_height,
                ui::ColorPalette::ACCENT);
}

void RegistrationScreen::render_error(
    ui::macos_window_controls::GPUContext& ctx,
    const ui::macos_window_controls::Rect& bounds
) {
    if (!state_.error_message) return;
    
    // Error box
    ctx.drawRoundedRect(bounds.x + 20, bounds.y + bounds.height - 60,
                       bounds.width - 40, 30, 8,
                       ui::ColorPalette::ACCENT_ERROR, 0.3f);
}

ui::macos_window_controls::Rect RegistrationScreen::get_content_bounds(
    const ui::macos_window_controls::Rect& bounds
) {
    return {
        bounds.x + 40,
        bounds.y + 60,
        bounds.width - 80,
        bounds.height - 140
    };
}

ui::macos_window_controls::Rect RegistrationScreen::get_input_bounds(
    const ui::macos_window_controls::Rect& bounds,
    int index
) {
    float y = bounds.y + 80 + index * 70;
    return {
        bounds.x + 40,
        y,
        bounds.width - 80,
        50
    };
}

ui::macos_window_controls::Rect RegistrationScreen::get_button_bounds(
    const ui::macos_window_controls::Rect& bounds,
    const std::string& button_id
) {
    if (button_id == "next") {
        return {
            bounds.x + bounds.width - 160,
            bounds.y + bounds.height - 80,
            120,
            44
        };
    }
    
    // back button
    return {
        bounds.x + 40,
        bounds.y + bounds.height - 80,
        80,
        44
    };
}

} // namespace veil::app::screens
