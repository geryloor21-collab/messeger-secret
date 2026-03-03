// Veil - Signal Protocol Implementation
// Copyright (C) 2024 Veil Contributors
// 
// Signal Protocol: Double Ratchet + X3DH
// Compatible with Signal specification

#ifndef VEIL_CORE_CRYPTO_SIGNAL_PROTOCOL_HPP
#define VEIL_CORE_CRYPTO_SIGNAL_PROTOCOL_HPP

#include <array>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace veil::crypto {

// ============================================================================
// Error Handling - Using std::expected (C++23)
// ============================================================================

enum class CryptoError {
    // X3DH Errors
    X3DH_INVALID_PUBLIC_KEY,
    X3DH_INVALID_SIGNATURE,
    X3DH_KEY_DERIVATION_FAILED,
    X3DH_INVALID_PARAMETERS,
    
    // Double Ratchet Errors
    RATCHET_INVALID_MESSAGE,
    RATCHET_INVALID_PREKEY_MESSAGE,
    RATCHET_DUPLICATE_MESSAGE,
    RATCHET_OUT_OF_ORDER_MESSAGE,
    RATCHET_SESSION_EXPIRED,
    RATCHET_INVALID_ROOT_KEY,
    RATCHET_INVALID_CHAIN_KEY,
    
    // General Crypto Errors
    INVALID_KEY,
    ENCRYPTION_FAILED,
    DECRYPTION_FAILED,
    SIGNATURE_FAILED,
    VERIFICATION_FAILED,
    RANDOM_GENERATION_FAILED,
    INVALID_NONCE,
    BUFFER_TOO_SMALL,
};

template<typename T>
using Result = std::expected<T, CryptoError>;

// ============================================================================
// Key Types (Ed25519 + X25519)
// ============================================================================

// Ed25519 key pair for signatures
struct Ed25519PublicKey : std::array<uint8_t, 32> {
    using array::array;
};

struct Ed25519PrivateKey : std::array<uint8_t, 64> {
    using array::array;
};

// X25519 key pair for DH (Curve25519)
struct X25519PublicKey : std::array<uint8_t, 32> {
    using array::array;
    
    static X25519PublicKey from_bytes(std::span<const uint8_t, 32> data) {
        X25519PublicKey key;
        std::copy(data.begin(), data.end(), key.begin());
        return key;
    }
};

struct X25519PrivateKey : std::array<uint8_t, 32> {
    using array::array;
};

// Identity key pair
struct IdentityKeyPair {
    X25519PublicKey public_key;
    X25519PrivateKey private_key;
    Ed25519PublicKey signed_prekey;
    Ed25519PrivateKey signed_prekey_private;
    
    // One-time prekeys (prekey bundle)
    std::vector<std::pair<X25519PublicKey, X25519PrivateKey>> onetime_prekeys;
};

// ============================================================================
// X3DH Key Agreement Protocol
// ============================================================================

// X3DH Identity Key Bundle (shared between users)
struct IdentityKeyBundle {
    X25519PublicKey identity_key;          // IK_A
    X25519PublicKey signed_prekey;         // SPK_A
    Ed25519PublicKey signed_prekey_sig;    // Signature of SPK_A by IK_A
    std::optional<X25519PublicKey> onetime_prekey; // OPK_A (optional)
};

// X3DH Result keys
struct X3DHResult {
    std::array<uint8_t, 32> shared_secret;    // DH1 || DH2 || DH3 || DH4
    std::array<uint8_t, 32> associated_data;  // Info for HKDF
};

// X3DH Key Agreement
class X3DHAgreement {
public:
    // Initiator initiates X3DH with responder's bundle
    static Result<X3DHResult> initiate(
        const IdentityKeyBundle& responder_bundle,
        const IdentityKeyPair& initiator_keys
    );
    
    // Responder processes initiator's message
    static Result<X3DHResult> respond(
        const X25519PublicKey& initiator_identity_key,
        const X25519PublicKey& initiator_ephemeral_key,
        const std::optional<X25519PublicKey>& initiator_onetime_key,
        const IdentityKeyPair& responder_keys,
        const IdentityKeyBundle& responder_bundle
    );
    
private:
    // DH functions (wrapper around libsodium or custom implementation)
    static Result<std::array<uint8_t, 32>> dh(
        const X25519PublicKey& public_key,
        const X25519PrivateKey& private_key
    );
    
    // HKDF-SHA256
    static Result<std::array<uint8_t, 32>> hkdf(
        std::span<const uint8_t> input_key_material,
        std::span<const uint8_t> salt,
        std::span<const uint8_t> info
    );
};

// ============================================================================
// Double Ratchet Algorithm
// ============================================================================

// Message keys derived from chain key
struct MessageKeys {
    std::array<uint8_t, 32> cipher_key;    // For AES-256-GCM
    std::array<uint8_t, 32> mac_key;       // For HMAC
    std::array<uint8_t, 32> iv;            // 12 bytes for AES-GCM
};

// Ratchet state
struct RatchetState {
    std::array<uint8_t, 32> root_key;          // DH ratchet root key
    std::array<uint8_t, 32> sending_chain_key; // Current sending chain key
    std::array<uint8_t, 32> receiving_chain_key; // Current receiving chain key
    X25519PublicKey sending_ratchet_key;        // Our current ratchet key pair
    X25519PrivateKey sending_ratchet_private;
    X25519PublicKey receiving_ratchet_key;     // Their current ratchet key
    uint32_t sending_message_number = 0;        // Our message number
    uint32_t receiving_message_number = 0;      // Their message number
    uint32_t previous_chain_length = 0;         // For out-of-order messages
};

// Symmetric-key ratchet (DH ratchet step)
class SymmetricKeyRatchet {
public:
    // Step 1: Derive new message keys from chain key
    static MessageKeys derive_message_keys(std::array<uint8_t, 32>& chain_key);
    
    // Step 2: Update chain key
    static void advance_chain_key(std::array<uint8_t, 32>& chain_key);
    
    // Step 3: DH ratchet step
    static Result<RatchetState> dh_ratchet(
        RatchetState& state,
        const X25519PublicKey& new_remote_public
    );
};

// ============================================================================
// Message Structure (Signal Protocol)
// ============================================================================

// Plaintext message
struct PlaintextMessage {
    std::vector<uint8_t> content;
    uint32_t message_id;
    uint64_t timestamp;
};

// Encrypted message with header
struct SignalMessage {
    // Header
    uint8_t message_version = 3;
    uint32_t sender_ratchet_key_offset;
    uint32_t previous_chain_count;
    uint32_t message_number;
    uint32_t chain_index;
    
    // Encrypted payload
    std::array<uint8_t, 12> nonce;
    std::vector<uint8_t> ciphertext; // Encrypted with AES-256-GCM
    std::array<uint8_t, 32> mac;    // HMAC-SHA256
    
    // Serialization
    std::vector<uint8_t> serialize() const;
    static Result<SignalMessage> deserialize(std::span<const uint8_t> data);
};

// Prekey message (for initial messages when recipient is offline)
struct PrekeyMessage {
    uint8_t message_version = 3;
    std::array<uint8_t, 32> identity_key;         // Sender's IK
    uint32_t base_key_offset;                      // Sender's initial ratchet key
    std::array<uint8_t, 32> onetime_prekey_id;    // OPK ID (0 if none)
    SignalMessage message;
    
    std::vector<uint8_t> serialize() const;
    static Result<PrekeyMessage> deserialize(std::span<const uint8_t> data);
};

// ============================================================================
// Session Management
// ============================================================================

// Session state for a conversation
struct Session {
    // Identity
    IdentityKeyPair local_identity;
    X25519PublicKey remote_identity;
    
    // Ratchet state (sending and receiving)
    RatchetState sending_ratchet;
    RatchetState receiving_ratchet;
    
    // Session info
    std::string_view remote_username;
    uint64_t created_at;
    uint64_t last_message_at;
    bool is_initialized = false;
};

// Session store interface (implemented by database layer)
class SessionStore {
public:
    virtual ~SessionStore() = default;
    virtual Result<std::optional<Session>> load_session(std::string_view username) = 0;
    virtual Result<void> save_session(const Session& session) = 0;
    virtual Result<void> delete_session(std::string_view username) = 0;
};

// ============================================================================
// Double Ratchet Session
// ============================================================================

class DoubleRatchetSession {
public:
    explicit DoubleRatchetSession(SessionStore& store) : store_(store) {}
    
    // Initialize session from X3DH result
    Result<void> initialize(
        const X3DHResult& x3dh_result,
        const IdentityKeyBundle& remote_bundle,
        const IdentityKeyPair& local_keys,
        std::string_view remote_username
    );
    
    // Initialize from prekey message (incoming)
    Result<void> initialize_from_prekey(
        const PrekeyMessage& prekey,
        const IdentityKeyBundle& local_bundle,
        const IdentityKeyPair& local_keys,
        std::string_view remote_username
    );
    
    // Encrypt a message
    Result<SignalMessage> encrypt(const PlaintextMessage& plaintext);
    
    // Decrypt a message
    Result<PlaintextMessage> decrypt(const SignalMessage& message);
    
    // Decrypt a prekey message
    Result<PlaintextMessage> decrypt_prekey(const PrekeyMessage& prekey);
    
    // Session state
    [[nodiscard]] const Session& session() const { return session_; }
    [[nodiscard]] bool is_initialized() const { return session_.is_initialized; }
    
private:
    // Process receiving chain
    Result<PlaintextMessage> skip_message_keys(uint32_t message_number);
    
    // Perform DH ratchet step
    Result<void> perform_dh_ratchet(const X25519PublicKey& remote_public);
    
    // Encrypt with AES-256-GCM
    static Result<std::vector<uint8_t>> aes_encrypt(
        std::span<const uint8_t> plaintext,
        std::span<const uint8_t, 32> key,
        std::span<const uint8_t, 12> nonce
    );
    
    // Decrypt with AES-256-GCM
    static Result<std::vector<uint8_t>> aes_decrypt(
        std::span<const uint8_t> ciphertext,
        std::span<const uint8_t, 32> key,
        std::span<const uint8_t, 12> nonce,
        std::span<const uint8_t, 16> tag
    );
    
    SessionStore& store_;
    Session session_;
    
    // Pending message queue for out-of-order messages
    struct DeferredMessage {
        SignalMessage message;
        uint32_t message_number;
    };
    std::vector<DeferredMessage> deferred_messages_;
};

// ============================================================================
// Signal Protocol Manager
// ============================================================================

class SignalProtocol {
public:
    SignalProtocol(SessionStore& session_store) 
        : session_store_(session_store) {}
    
    // Create new identity for user
    static Result<IdentityKeyPair> generate_identity();
    
    // Create signed prekey
    static Result<std::pair<X25519PublicKey, Ed25519PrivateKey>> generate_signed_prekey(
        const IdentityKeyPair& identity
    );
    
    // Generate one-time prekeys
    static Result<std::vector<std::pair<uint32_t, std::pair<X25519PublicKey, X25519PrivateKey>>>> 
    generate_onetime_prekeys(size_t count);
    
    // Get prekey bundle for sharing
    IdentityKeyBundle get_prekey_bundle(const IdentityKeyPair& identity);
    
    // Session management
    DoubleRatchetSession& get_or_create_session(std::string_view username);
    
    // Encrypt message to recipient
    Result<std::vector<uint8_t>> encrypt_message(
        std::string_view recipient,
        std::span<const uint8_t> plaintext
    );
    
    // Decrypt message from sender
    Result<std::vector<uint8_t>> decrypt_message(
        std::string_view sender,
        std::span<const uint8_t> ciphertext
    );
    
    // Handle prekey message
    Result<std::vector<uint8_t>> handle_prekey_message(
        std::span<const uint8_t> prekey_data
    );
    
private:
    SessionStore& session_store_;
    std::vector<std::unique_ptr<DoubleRatchetSession>> sessions_;
};

// ============================================================================
// Key Derivation Functions
// ============================================================================

namespace kdf {

// HKDF-SHA256 (RFC 5869)
Result<std::array<uint8_t, 32>> hkdf_sha256(
    std::span<const uint8_t> ikm,
    std::span<const uint8_t, 32> salt,
    std::span<const uint8_t> info
);

// Triple DH derivation
Result<std::array<uint8_t, 32>> triple_dh_derive(
    const X25519PublicKey& dh1,
    const X25519PublicKey& dh2,
    const X25519PublicKey& dh3,
    const X25519PublicKey& dh4
);

// Message key derivation (from chain key)
Result<std::array<uint8_t, 32>> message_key_derive(
    std::span<const uint8_t, 32> chain_key,
    std::span<const uint8_t> info
);

// Chain key advancement
Result<std::array<uint8_t, 32>> advance_chain_key(
    std::span<const uint8_t, 32> chain_key
);

} // namespace kdf

// ============================================================================
// Secure Memory (Memory Safety)
// ============================================================================

template<typename T>
class SecureBuffer {
public:
    explicit SecureBuffer(size_t size) : data_(size), owns_memory_(true) {}
    
    explicit SecureBuffer(T* data, size_t size) : data_(data, size), owns_memory_(false) {}
    
    ~SecureBuffer() {
        if (owns_memory_ && !data_.empty()) {
            secure_erase(data_.data(), data_.size());
        }
    }
    
    // Non-copyable
    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;
    
    // Movable
    SecureBuffer(SecureBuffer&& other) noexcept 
        : data_(std::move(other.data_)), owns_memory_(other.owns_memory_) {
        other.owns_memory_ = false;
    }
    
    SecureBuffer& operator=(SecureBuffer&& other) noexcept {
        if (this != &other) {
            if (owns_memory_ && !data_.empty()) {
                secure_erase(data_.data(), data_.size());
            }
            data_ = std::move(other.data_);
            owns_memory_ = other.owns_memory_;
            other.owns_memory_ = false;
        }
        return *this;
    }
    
    [[nodiscard]] T* data() noexcept { return data_.data(); }
    [[nodiscard]] const T* data() const noexcept { return data_.data(); }
    [[nodiscard]] size_t size() const noexcept { return data_.size(); }
    
private:
    std::vector<T> data_;
    bool owns_memory_ = true;
    
    static void secure_erase(T* ptr, size_t size) {
        volatile uint8_t* p = reinterpret_cast<volatile uint8_t*>(ptr);
        while (size--) {
            *p++ = 0;
        }
    }
};

} // namespace veil::crypto

#endif // VEIL_CORE_CRYPTO_SIGNAL_PROTOCOL_HPP
