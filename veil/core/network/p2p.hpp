// Veil - Network P2P communication
// WebRTC-like P2P over Tor

#ifndef VEIL_CORE_NETWORK_P2P_HPP
#define VEIL_CORE_NETWORK_P2P_HPP

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace veil::network {

// ============================================================================
// Error Handling
// ============================================================================

enum class NetworkError {
    CONNECTION_FAILED,
    CONNECTION_TIMEOUT,
    CONNECTION_CLOSED,
    MESSAGE_TOO_LARGE,
    ENCODE_FAILED,
    DECODE_FAILED,
    PEER_NOT_FOUND,
    PROTOCOL_ERROR,
    CRYPTO_ERROR,
};

template<typename T>
using Result = std::expected<T, NetworkError>;

// ============================================================================
// Message Types
// ============================================================================

enum class MessageType : uint8_t {
    // Handshake
    HELLO = 0x01,
    WELCOME = 0x02,
    
    // Messaging
    TEXT_MESSAGE = 0x10,
    MEDIA_MESSAGE = 0x11,
    TYPING = 0x12,
    REACTION = 0x13,
    READ_RECEIPT = 0x14,
    DELIVERY_RECEIPT = 0x15,
    
    // Calls
    CALL_OFFER = 0x20,
    CALL_ANSWER = 0x21,
    CALL_ICE = 0x22,
    CALL_END = 0x23,
    
    // Control
    PING = 0x30,
    PONG = 0x31,
    DISCONNECT = 0x32,
    ERROR = 0xFF,
};

// ============================================================================
// Network Message
// ============================================================================

struct Message {
    MessageType type;
    std::string sender_id;
    std::string recipient_id;
    std::vector<uint8_t> payload;
    uint64_t timestamp;
    std::optional<std::string> message_id;
    
    std::vector<uint8_t> serialize() const;
    static Result<Message> deserialize(std::span<const uint8_t> data);
};

// ============================================================================
// Peer Connection
// ============================================================================

enum class ConnectionState {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    AUTHENTICATED,
    ERROR,
};

struct PeerInfo {
    std::string peer_id;
    std::string username;
    std::string onion_address;
    uint16_t port = 80;
    ConnectionState state = ConnectionState::DISCONNECTED;
    uint64_t connected_at = 0;
    uint64_t last_ping = 0;
    int latency_ms = 0;
};

class PeerConnection {
public:
    PeerConnection(std::string peer_id);
    virtual ~PeerConnection() = default;
    
    // Connect to peer
    virtual Result<void> connect(std::string_view onion_address, uint16_t port) = 0;
    
    // Disconnect
    virtual void disconnect() = 0;
    
    // Send message
    virtual Result<void> send(const Message& message) = 0;
    
    // Receive message (async)
    virtual void on_message(std::function<void(const Message&)> callback) = 0;
    
    // Connection state
    [[nodiscard]] ConnectionState state() const { return state_; }
    [[nodiscard]] const PeerInfo& info() const { return info_; }
    
protected:
    PeerInfo info_;
    ConnectionState state_ = ConnectionState::DISCONNECTED;
    std::function<void(const Message&)> message_callback_;
};

// ============================================================================
// Peer Manager
// ============================================================================

class PeerManager {
public:
    PeerManager();
    ~PeerManager();
    
    // Connect to peer
    Result<std::shared_ptr<PeerConnection>> connect_peer(
        std::string_view peer_id,
        std::string_view onion_address,
        uint16_t port = 80
    );
    
    // Disconnect from peer
    void disconnect_peer(std::string_view peer_id);
    
    // Get peer connection
    std::shared_ptr<PeerConnection> get_peer(std::string_view peer_id);
    
    // Get all connected peers
    std::vector<PeerInfo> get_connected_peers();
    
    // Broadcast to all peers
    Result<void> broadcast(const Message& message);
    
    // Events
    void on_peer_connected(std::function<void(const PeerInfo&)> callback);
    void on_peer_disconnected(std::function<void(std::string_view)> callback);
    void on_message(std::function<void(std::string_view, const Message&)> callback);
    
private:
    std::unordered_map<std::string, std::shared_ptr<PeerConnection>> peers_;
    std::function<void(const PeerInfo&)> on_connected_callback_;
    std::function<void(std::string_view)> on_disconnected_callback_;
    std::function<void(std::string_view, const Message&)> on_message_callback_;
};

// ============================================================================
// Call Manager (Voice over IP)
// ============================================================================

enum class CallState {
    IDLE,
    RINGING,
    CONNECTING,
    CONNECTED,
    ON_HOLD,
    ENDED,
    FAILED,
};

struct CallInfo {
    std::string call_id;
    std::string caller_id;
    std::string callee_id;
    CallState state = CallState::IDLE;
    bool is_outgoing = true;
    uint64_t started_at = 0;
    uint64_t duration = 0;
    int audio_latency_ms = 0;
};

class CallManager {
public:
    CallManager(PeerManager& peer_manager);
    ~CallManager();
    
    // Start outgoing call
    Result<std::string> start_call(std::string_view peer_id);
    
    // Answer incoming call
    Result<void> answer_call(std::string_view call_id);
    
    // Reject call
    Result<void> reject_call(std::string_view call_id);
    
    // End call
    Result<void> end_call(std::string_view call_id);
    
    // Hold call
    Result<void> hold_call(std::string_view call_id);
    
    // Resume call
    Result<void> resume_call(std::string_view call_id);
    
    // Get call info
    std::optional<CallInfo> get_call(std::string_view call_id);
    
    // Mute/unmute
    Result<void> set_muted(std::string_view call_id, bool muted);
    Result<void> set_speaker_enabled(std::string_view call_id, bool enabled);
    
    // Events
    void on_incoming_call(std::function<void(const CallInfo&)> callback);
    void on_call_state_changed(std::function<void(std::string_view, CallState)> callback);
    
private:
    PeerManager& peer_manager_;
    std::unordered_map<std::string, CallInfo> active_calls_;
    std::function<void(const CallInfo&)> on_incoming_callback_;
    std::function<void(std::string_view, CallState)> on_state_callback_;
    bool is_muted_ = false;
    bool speaker_enabled_ = true;
};

// ============================================================================
// File Transfer
// ============================================================================

enum class TransferState {
    PENDING,
    CONNECTING,
    TRANSFERRING,
    PAUSED,
    COMPLETED,
    FAILED,
    CANCELLED,
};

struct TransferInfo {
    std::string transfer_id;
    std::string file_name;
    uint64_t file_size = 0;
    uint64_t transferred = 0;
    TransferState state = TransferState::PENDING;
    float progress = 0.0f;
    std::string peer_id;
    bool is_incoming = true;
    uint64_t started_at = 0;
    uint64_t completed_at = 0;
};

class FileTransfer {
public:
    FileTransfer();
    virtual ~FileTransfer() = default;
    
    // Start transfer
    virtual Result<void> start(
        std::string_view peer_id,
        std::string_view file_path,
        bool upload
    ) = 0;
    
    // Pause
    virtual void pause() = 0;
    
    // Resume
    virtual void resume() = 0;
    
    // Cancel
    virtual void cancel() = 0;
    
    // Get progress
    [[nodiscard]] float progress() const { return progress_; }
    [[nodiscard]] TransferState state() const { return state_; }
    
    // Progress callback
    void on_progress(std::function<void(float)> callback);
    
protected:
    TransferInfo info_;
    TransferState state_ = TransferState::PENDING;
    float progress_ = 0.0f;
    std::function<void(float)> progress_callback_;
};

class TransferManager {
public:
    TransferManager(PeerManager& peer_manager);
    ~TransferManager();
    
    // Send file
    Result<std::string> send_file(
        std::string_view peer_id,
        std::string_view file_path
    );
    
    // Accept incoming transfer
    Result<void> accept_transfer(std::string_view transfer_id);
    
    // Reject incoming transfer
    Result<void> reject_transfer(std::string_view transfer_id);
    
    // Cancel transfer
    Result<void> cancel_transfer(std::string_view transfer_id);
    
    // Pause/resume
    Result<void> pause_transfer(std::string_view transfer_id);
    Result<void> resume_transfer(std::string_view transfer_id);
    
    // Get transfer info
    std::optional<TransferInfo> get_transfer(std::string_view transfer_id);
    
    // Get all transfers
    std::vector<TransferInfo> get_all_transfers();
    
    // Events
    void on_incoming_transfer(std::function<void(const TransferInfo&)> callback);
    void on_transfer_progress(std::function<void(std::string_view, float)> callback);
    void on_transfer_complete(std::function<void(std::string_view)> callback);
    
private:
    PeerManager& peer_manager_;
    std::unordered_map<std::string, std::shared_ptr<FileTransfer>> transfers_;
    std::function<void(const TransferInfo&)> on_incoming_callback_;
    std::function<void(std::string_view, float)> on_progress_callback_;
    std::function<void(std::string_view)> on_complete_callback_;
};

// ============================================================================
// Network Manager (Main Interface)
// ============================================================================

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();
    
    // Initialize
    Result<void> initialize();
    
    // Shutdown
    void shutdown();
    
    // Get peer manager
    PeerManager& peers() { return *peer_manager_; }
    
    // Get call manager
    CallManager& calls() { return *call_manager_; }
    
    // Get transfer manager
    TransferManager& transfers() { return *transfer_manager_; }
    
    // Get network status
    struct NetworkStatus {
        bool is_connected = false;
        uint32_t connected_peers = 0;
        uint32_t active_calls = 0;
        uint32_t active_transfers = 0;
        uint64_t bytes_sent = 0;
        uint64_t bytes_received = 0;
    };
    
    NetworkStatus status() const;
    
    // Stats
    void reset_stats();
    
private:
    std::unique_ptr<PeerManager> peer_manager_;
    std::unique_ptr<CallManager> call_manager_;
    std::unique_ptr<TransferManager> transfer_manager_;
    bool initialized_ = false;
};

} // namespace veil::network

#endif // VEIL_CORE_NETWORK_P2P_HPP
