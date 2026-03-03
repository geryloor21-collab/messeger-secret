// Veil - Account System with BIP39 Mnemonic Recovery
// Copyright (C) 2024 Veil Contributors
//
// Account registration and recovery through 12-word BIP39 mnemonic

#ifndef VEIL_CORE_ACCOUNT_HPP
#define VEIL_CORE_ACCOUNT_HPP

#include <array>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace veil::account {

// ============================================================================
// Error Handling
// ============================================================================

enum class AccountError {
    // Mnemonic errors
    MNEMONIC_INVALID_WORD,
    MNEMONIC_INVALID_CHECKSUM,
    MNEMONIC_WORD_COUNT_MISMATCH,
    MNEMONIC_NOT_FOUND,
    
    // Username errors
    USERNAME_INVALID_FORMAT,
    USERNAME_TOO_SHORT,
    USERNAME_TOO_LONG,
    USERNAME_INVALID_CHARACTERS,
    USERNAME_TAKEN,
    USERNAME_AVAILABLE,
    
    // Password errors
    PASSWORD_TOO_SHORT,
    PASSWORD_WEAK,
    PASSWORD_MISMATCH,
    
    // Account errors
    ACCOUNT_NOT_FOUND,
    ACCOUNT_ALREADY_EXISTS,
    ACCOUNT_LOCKED,
    ACCOUNT_BANNED,
    
    // Recovery errors
    RECOVERY_FAILED,
    RECOVERY_PHRASE_MISMATCH,
    
    // Storage errors
    STORAGE_ERROR,
    ENCRYPTION_ERROR,
    
    // Network errors
    NETWORK_ERROR,
    ONION_SERVICE_ERROR,
};

template<typename T>
using Result = std::expected<T, AccountError>;

// ============================================================================
// BIP39 Mnemonic (12 words = 128 bits + 4 bits checksum = 132 bits)
// ============================================================================

struct MnemonicPhrase {
    static constexpr int WORD_COUNT = 12;
    static constexpr int ENTROPY_BITS = 128;
    static constexpr int CHECKSUM_BITS = 4;
    static constexpr int TOTAL_BITS = ENTROPY_BITS + CHECKSUM_BITS;
    
    // Word list (2048 words - English)
    static constexpr std::string_view WORDLIST[]; // Defined in implementation
    
    std::array<std::string, WORD_COUNT> words;
    
    // Generate new mnemonic
    static MnemonicPhrase generate();
    
    // Generate from entropy
    static MnemonicPhrase generate_from_entropy(std::span<const uint8_t, 16> entropy);
    
    // Parse mnemonic string
    static Result<MnemonicPhrase> parse(std::string_view mnemonic_string);
    
    // Validate mnemonic
    Result<void> validate() const;
    
    // Convert to entropy (for key derivation)
    [[nodiscard]] std::array<uint8_t, 16> to_entropy() const;
    
    // Convert to string
    [[nodiscard]] std::string to_string() const;
    
    // Get word index
    [[nodiscard]] std::optional<int> get_word_index(std::string_view word) const;
    
private:
    // Compute checksum
    static std::array<uint8_t, CHECKSUM_BITS> compute_checksum(std::span<const uint8_t, 16> entropy);
};

// ============================================================================
// Username (validated, unique identifier)
// ============================================================================

struct Username {
    static constexpr size_t MIN_LENGTH = 5;
    static constexpr size_t MAX_LENGTH = 32;
    static constexpr std::string_view REGEX = "^[a-zA-Z0-9_]+$";
    
    std::string value;
    
    // Validate username
    static Result<Username> create(std::string_view username);
    
    // Check availability (requires network query)
    Result<bool> check_availability() const;
    
    // Get onion address from username
    [[nodiscard]] std::string to_onion_address() const;
    
    [[nodiscard]] bool is_valid() const;
};

// ============================================================================
// Master Key (derived from mnemonic + password)
// ============================================================================

struct MasterKey {
    // Ed25519 keys for identity
    std::array<uint8_t, 32> identity_public_key{};
    std::array<uint8_t, 64> identity_private_key{};
    
    // X25519 keys for key agreement
    std::array<uint8_t, 32> agreement_public_key{};
    std::array<uint8_t, 64> agreement_private_key{};
    
    // Onion service keys
    std::array<uint8_t, 64> onion_private_key{}; // Ed25519 for Tor v3
    
    // Derive from mnemonic and password
    static Result<MasterKey> derive(
        const MnemonicPhrase& mnemonic,
        std::string_view password
    );
    
    // Derive from existing seed
    static MasterKey derive_from_seed(std::span<const uint8_t> seed);
};

// ============================================================================
// Account Data (stored locally, encrypted)
// ============================================================================

struct AccountProfile {
    Username username;
    std::string display_name;
    std::string bio;
    std::array<uint8_t, 32> avatar_hash{};
    uint64_t created_at;
    uint64_t last_seen;
    
    // Verification status
    bool is_verified = false;
    
    // Privacy settings
    bool allowVoiceCalls = true;
    bool allowFileTransfer = true;
    bool showOnlineStatus = true;
    bool showReadReceipts = true;
};

struct Account {
    MasterKey master_key;
    AccountProfile profile;
    std::string onion_address; // "xxxx.onion"
    
    // Encrypted database key
    std::array<uint8_t, 32> database_key{};
    
    // Recovery info
    MnemonicPhrase recovery_phrase;
    uint64_t created_at;
    uint64_t last_login;
    
    // Security
    bool is_locked = false;
    uint32_t failed_login_attempts = 0;
};

// ============================================================================
// Registration Flow
// ============================================================================

struct RegistrationRequest {
    Username username;
    std::string password;
    MnemonicPhrase recovery_phrase;
    bool terms_accepted = false;
    bool privacy_accepted = false;
};

struct RegistrationStep {
    enum class Type {
        USERNAME_INPUT,
        PASSWORD_INPUT,
        RECOVERY_PHRASE_GENERATION,
        RECOVERY_PHRASE_CONFIRMATION,
        TOR_INITIALIZATION,
        COMPLETE
    };
    
    Type type;
    std::string instruction;
    bool can_skip = false;
    bool can_go_back = true;
};

class RegistrationFlow {
public:
    RegistrationFlow();
    
    // Start registration
    Result<void> start();
    
    // Get current step
    [[nodiscard]] const RegistrationStep& current_step() const;
    
    // Process step - username
    Result<void> set_username(const Username& username);
    
    // Process step - password
    Result<void> set_password(std::string_view password);
    
    // Process step - generate/confirm recovery phrase
    Result<MnemonicPhrase> generate_recovery_phrase();
    Result<void> confirm_recovery_phrase(const MnemonicPhrase& confirmation);
    
    // Complete registration
    Result<std::unique_ptr<Account>> complete();
    
    // Go back to previous step
    void go_back();
    
    // Get progress (0-100)
    [[nodiscard]] float progress() const;
    
private:
    std::optional<Username> username_;
    std::optional<std::string> password_;
    std::optional<MnemonicPhrase> recovery_phrase_;
    std::optional<MnemonicPhrase> recovery_confirmation_;
    std::vector<RegistrationStep> steps_;
    size_t current_step_index_ = 0;
    bool terms_accepted_ = false;
    bool privacy_accepted_ = false;
    
    void initialize_steps();
    Result<void> validate_current_step();
};

// ============================================================================
// Login Flow
// ============================================================================

struct LoginRequest {
    Username username;
    std::string password;
    bool remember_device = false;
};

class LoginFlow {
public:
    LoginFlow();
    
    // Start login
    Result<void> start();
    
    // Login with username/password
    Result<std::unique_ptr<Account>> login(const LoginRequest& request);
    
    // Login with recovery phrase
    Result<std::unique_ptr<Account>> login_with_recovery(const MnemonicPhrase& phrase);
    
    // Logout
    void logout();
    
    // Lock account
    void lock();
    
    // Unlock with password
    Result<void> unlock(std::string_view password);
    
    // Unlock with biometric
    Result<void> unlock_with_biometric();
    
private:
    std::unique_ptr<Account> account_;
    bool is_locked_ = false;
};

// ============================================================================
// Account Recovery
// ============================================================================

class AccountRecovery {
public:
    AccountRecovery() = default;
    
    // Recovery is ONLY possible through mnemonic phrase
    // No email, no SMS, no phone number
    
    // Recover account from mnemonic
    static Result<std::unique_ptr<Account>> recover(
        const MnemonicPhrase& phrase,
        std::string_view password
    );
    
    // Verify recovery phrase validity
    static Result<bool> verify_phrase(const MnemonicPhrase& phrase);
    
    // Change password (requires knowing current password)
    Result<void> change_password(
        std::string_view current_password,
        std::string_view new_password
    );
    
    // ⚠️ DANGER: Reset account (loses all data!)
    // Only possible if user has recovery phrase
    static Result<void> reset_account(
        const MnemonicPhrase& phrase
    );
};

// ============================================================================
// Password Strength Checker
// ============================================================================

struct PasswordStrength {
    enum class Level {
        VERY_WEAK,   // < 8 chars
        WEAK,        // 8-11 chars, no mix
        FAIR,        // 12+ chars, some mix
        STRONG,      // 16+ chars, mixed case + numbers + symbols
        VERY_STRONG  // 20+ chars, all character types
    };
    
    Level level;
    int score; // 0-100
    std::vector<std::string> suggestions;
    
    static PasswordStrength evaluate(std::string_view password);
    
    static constexpr int MINIMUM_STRONG_PASSWORD_LENGTH = 12;
};

// ============================================================================
// Account Store (local encrypted storage)
// ============================================================================

class AccountStore {
public:
    AccountStore() = default;
    virtual ~AccountStore() = default;
    
    // Save account locally
    virtual Result<void> save(const Account& account) = 0;
    
    // Load account
    virtual Result<std::unique_ptr<Account>> load() = 0;
    
    // Delete account
    virtual Result<void> delete_account() = 0;
    
    // Check if account exists
    [[nodiscard]] virtual bool has_account() const = 0;
    
    // Lock account
    virtual Result<void> lock() = 0;
    
    // Unlock account
    virtual Result<void> unlock(std::string_view password) = 0;
    
protected:
    std::unique_ptr<Account> current_account_;
};

} // namespace veil::account

#endif // VEIL_CORE_ACCOUNT_HPP
