// Veil - Database encrypted storage
// Encrypted SQLite-like storage

#ifndef VEIL_CORE_DATABASE_STORAGE_HPP
#define VEIL_CORE_DATABASE_STORAGE_HPP

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace veil::database {

// ============================================================================
// Error Handling
// ============================================================================

enum class DatabaseError {
    NOT_FOUND,
    ALREADY_EXISTS,
    CORRUPTED,
    ENCRYPTION_FAILED,
    DECRYPTION_FAILED,
    QUOTA_EXCEEDED,
    IO_ERROR,
    TRANSACTION_FAILED,
};

template<typename T>
using Result = std::expected<T, DatabaseError>;

// ============================================================================
// Value Types
// ============================================================================

using Value = std::variant<
    std::monostate,
    int64_t,
    double,
    bool,
    std::string,
    std::vector<uint8_t>
>;

// ============================================================================
// Row and Table
// ============================================================================

struct Row {
    std::unordered_map<std::string, Value> columns;
    uint64_t id = 0;
    uint64_t created_at = 0;
    uint64_t updated_at = 0;
};

struct Table {
    std::string name;
    std::vector<std::string> columns;
    std::vector<Row> rows;
};

// ============================================================================
// Encrypted Storage
// ============================================================================

class EncryptedStorage {
public:
    EncryptedStorage();
    ~EncryptedStorage();
    
    // Initialize with master key
    Result<void> initialize(std::span<const uint8_t, 32> master_key);
    
    // Open database
    Result<void> open(std::string_view path);
    
    // Close database
    void close();
    
    // Create table
    Result<void> create_table(std::string_view name, 
                             const std::vector<std::string>& columns);
    
    // Drop table
    Result<void> drop_table(std::string_view name);
    
    // Insert row
    Result<uint64_t> insert(std::string_view table, const Row& row);
    
    // Update row
    Result<void> update(std::string_view table, uint64_t id, const Row& row);
    
    // Delete row
    Result<void> remove(std::string_view table, uint64_t id);
    
    // Query - get single row
    Result<std::optional<Row>> get(std::string_view table, uint64_t id);
    
    // Query - get multiple rows
    Result<std::vector<Row>> query(std::string_view table);
    
    // Transaction support
    Result<void> begin_transaction();
    Result<void> commit();
    Result<void> rollback();
    
private:
    std::string db_path_;
    std::array<uint8_t, 32> master_key_{};
    bool is_initialized_ = false;
    bool in_transaction_ = false;
    
    // In-memory cache
    std::unordered_map<std::string, Table> tables_;
    
    // Encryption helpers
    std::vector<uint8_t> encrypt(std::span<const uint8_t> data);
    Result<std::vector<uint8_t>> decrypt(std::span<const uint8_t> data);
    
    // File I/O
    Result<void> save_to_disk();
    Result<void> load_from_disk();
};

// ============================================================================
// Message Storage
// ============================================================================

struct Message {
    uint64_t id = 0;
    std::string chat_id;
    std::string sender_id;
    std::string recipient_id;
    std::vector<uint8_t> encrypted_content;
    std::vector<uint8_t> nonce;
    std::vector<uint8_t> mac;
    uint64_t timestamp = 0;
    bool is_delivered = false;
    bool is_read = false;
    std::optional<std::string> reaction;
};

class MessageStore {
public:
    MessageStore(EncryptedStorage& storage);
    
    // Save message
    Result<uint64_t> save_message(const Message& msg);
    
    // Get message
    Result<std::optional<Message>> get_message(uint64_t id);
    
    // Get messages for chat
    Result<std::vector<Message>> get_chat_messages(std::string_view chat_id,
                                                    uint64_t since = 0,
                                                    uint64_t limit = 100);
    
    // Mark as delivered
    Result<void> mark_delivered(uint64_t message_id);
    
    // Mark as read
    Result<void> mark_read(uint64_t message_id);
    
    // Delete message
    Result<void> delete_message(uint64_t message_id);
    
    // Search messages
    Result<std::vector<Message>> search(std::string_view query);
    
private:
    EncryptedStorage& storage_;
};

// ============================================================================
// Contact Storage
// ============================================================================

struct Contact {
    uint64_t id = 0;
    std::string username;
    std::string display_name;
    std::string avatar_hash;
    std::string onion_address;
    std::vector<uint8_t> public_key;
    bool is_verified = false;
    bool is_blocked = false;
    uint64_t last_seen = 0;
    uint64_t added_at = 0;
};

class ContactStore {
public:
    ContactStore(EncryptedStorage& storage);
    
    // Add contact
    Result<uint64_t> add_contact(const Contact& contact);
    
    // Update contact
    Result<void> update_contact(const Contact& contact);
    
    // Remove contact
    Result<void> remove_contact(uint64_t id);
    
    // Get contact
    Result<std::optional<Contact>> get_contact(uint64_t id);
    
    // Get contact by username
    Result<std::optional<Contact>> get_by_username(std::string_view username);
    
    // Get all contacts
    Result<std::vector<Contact>> get_all_contacts();
    
    // Block/unblock
    Result<void> set_blocked(uint64_t id, bool blocked);
    
    // Verify
    Result<void> set_verified(uint64_t id, bool verified);
    
private:
    EncryptedStorage& storage_;
};

// ============================================================================
// Chat Storage
// ============================================================================

struct Chat {
    uint64_t id = 0;
    std::string chat_id;  // UUID
    std::string name;
    std::vector<std::string> participants;
    bool is_group = false;
    uint64_t created_at = 0;
    uint64_t last_message_at = 0;
    std::optional<std::string> avatar_hash;
    std::optional<std::string> pinned_message;
};

class ChatStore {
public:
    ChatStore(EncryptedStorage& storage);
    
    // Create chat
    Result<uint64_t> create_chat(const Chat& chat);
    
    // Update chat
    Result<void> update_chat(const Chat& chat);
    
    // Delete chat
    Result<void> delete_chat(uint64_t id);
    
    // Get chat
    Result<std::optional<Chat>> get_chat(uint64_t id);
    
    // Get chat by chat_id
    Result<std::optional<Chat>> get_by_chat_id(std::string_view chat_id);
    
    // Get all chats
    Result<std::vector<Chat>> get_all_chats();
    
    // Get chats for user
    Result<std::vector<Chat>> get_user_chats(std::string_view user_id);
    
private:
    EncryptedStorage& storage_;
};

// ============================================================================
// Settings Storage
// ============================================================================

struct AppSettings {
    // Privacy
    bool show_online_status = true;
    bool show_read_receipts = true;
    bool show_typing_indicator = true;
    bool allow_group_invites = true;
    
    // Security
    bool auto_lock_enabled = false;
    uint32_t auto_lock_timeout = 300; // seconds
    bool biometric_enabled = false;
    
    // Notifications
    bool notifications_enabled = true;
    bool notification_sound = true;
    bool notification_preview = true;
    
    // Appearance
    std::string theme = "dark";
    std::string language = "en";
    float font_size = 14.0f;
    
    // Network
    bool use_tor = true;
    std::string socks5_proxy;
    uint16_t connection_timeout = 30;
    
    // Storage
    uint64_t max_cache_size = 1024 * 1024 * 1024; // 1GB
    bool auto_delete_old_messages = false;
    uint32_t message_retention_days = 365;
};

class SettingsStore {
public:
    SettingsStore(EncryptedStorage& storage);
    
    // Get settings
    Result<AppSettings> get_settings();
    
    // Save settings
    Result<void> save_settings(const AppSettings& settings);
    
    // Reset to defaults
    Result<void> reset_settings();
    
private:
    EncryptedStorage& storage_;
};

// ============================================================================
// Database Manager (Main Interface)
// ============================================================================

class DatabaseManager {
public:
    DatabaseManager();
    ~DatabaseManager();
    
    // Initialize database
    Result<void> initialize(std::span<const uint8_t, 32> master_key);
    
    // Open database
    Result<void> open(std::string_view path);
    
    // Close database
    void close();
    
    // Get storage
    EncryptedStorage& storage() { return storage_; }
    
    // Get stores
    MessageStore& messages() { return *messages_; }
    ContactStore& contacts() { return *contacts_; }
    ChatStore& chats() { return *chats_; }
    SettingsStore& settings() { return *settings_; }
    
    // Vacuum/optimize
    Result<void> vacuum();
    
    // Export data
    Result<std::vector<uint8_t>> export_data();
    
    // Import data
    Result<void> import_data(std::span<const uint8_t> data);
    
private:
    EncryptedStorage storage_;
    std::unique_ptr<MessageStore> messages_;
    std::unique_ptr<ContactStore> contacts_;
    std::unique_ptr<ChatStore> chats_;
    std::unique_ptr<SettingsStore> settings_;
    bool initialized_ = false;
};

} // namespace veil::database

#endif // VEIL_CORE_DATABASE_STORAGE_HPP
