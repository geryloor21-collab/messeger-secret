// Veil - GPU Renderer (Cross-platform)
// Copyright (C) 2024 Veil Contributors
//
// Vulkan/Metal/DX12 GPU Renderer

#ifndef VEIL_UI_RENDERER_GPU_RENDERER_HPP
#define VEIL_UI_RENDERER_GPU_RENDERER_HPP

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "../components/macos_window_controls.hpp"

namespace veil::ui::renderer {

// ============================================================================
// Error Handling
// ============================================================================

enum class RendererError {
    INITIALIZATION_FAILED,
    DEVICE_NOT_FOUND,
    SWAPCHAIN_FAILED,
    RENDER_PASS_FAILED,
    DRAW_FAILED,
    SHADER_COMPILATION_FAILED,
    TEXTURE_LOAD_FAILED,
    FONT_LOAD_FAILED,
    OUT_OF_MEMORY,
    NOT_SUPPORTED,
};

template<typename T>
using Result = std::expected<T, RendererError>;

// ============================================================================
// GPU Capabilities
// ============================================================================

struct GPUCapabilities {
    bool supports_vulkan = false;
    bool supports_dx12 = false;
    bool supports_metal = false;
    bool supports_compute_shaders = false;
    bool supports_raytracing = false;
    bool supports_mesh_shaders = false;
    uint32_t max_texture_size = 0;
    uint32_t max_uniform_buffer_size = 0;
    uint32_t max_storage_buffer_size = 0;
    uint32_t max_compute_workgroup_invocations = 0;
    uint32_t vendor_id = 0;
    uint32_t device_id = 0;
    std::string device_name;
};

// ============================================================================
// Shader Program
// ============================================================================

struct ShaderProgram {
    uint64_t id = 0;
    std::string name;
    // Internal shader handle (platform-specific)
    void* handle = nullptr;
};

struct ShaderSource {
    std::string_view vertex_source;
    std::string_view fragment_source;
    std::string_view compute_source;
};

// ============================================================================
// Pipeline State
// ============================================================================

enum class BlendMode {
    NONE,
    ALPHA,
    ADDITIVE,
    MULTIPLY,
};

enum class DepthMode {
    NONE,
    READ,
    WRITE,
    READ_WRITE,
};

enum class CullMode {
    NONE,
    FRONT,
    BACK,
};

struct PipelineState {
    BlendMode blend_mode = BlendMode::ALPHA;
    DepthMode depth_mode = DepthMode::NONE;
    CullMode cull_mode = CullMode::BACK;
    bool scissor_enabled = false;
    bool viewport_enabled = false;
    
    // Viewport
    float viewport_x = 0, viewport_y = 0;
    float viewport_width = 0, viewport_height = 0;
    
    // Scissor
    int scissor_x = 0, scissor_y = 0;
    int scissor_width = 0, scissor_height = 0;
};

// ============================================================================
// Vertex Format
// ============================================================================

enum class VertexFormat {
    FLOAT,
    FLOAT2,
    FLOAT3,
    FLOAT4,
    INT,
    INT2,
    INT3,
    INT4,
    UINT,
    UINT2,
    UINT3,
    UINT4,
};

struct VertexAttribute {
    std::string name;
    VertexFormat format;
    size_t offset;
};

struct VertexLayout {
    std::vector<VertexAttribute> attributes;
    size_t stride = 0;
};

// ============================================================================
// Buffer
// ============================================================================

enum class BufferUsage {
    VERTEX,
    INDEX,
    UNIFORM,
    STORAGE,
    STAGING,
};

enum class MemoryUsage {
    GPU_ONLY,
    CPU_ONLY,
    CPU_TO_GPU,
    GPU_TO_CPU,
};

struct Buffer {
    uint64_t id = 0;
    size_t size = 0;
    BufferUsage usage;
    MemoryUsage memory_usage;
    void* handle = nullptr;
    
    // Map for CPU access
    void* map();
    void unmap();
};

// ============================================================================
// Texture
// ============================================================================

enum class TextureFormat {
    R8,
    RG8,
    RGBA8,
    RGBA8_SRGB,
    R16,
    RG16,
    RGBA16,
    R16F,
    RG16F,
    RGBA16F,
    R32F,
    RG32F,
    RGBA32F,
    D16,
    D24,
    D32F,
    D24S8,
    D32FS8,
    BC1,
    BC1_SRGB,
    BC2,
    BC2_SRGB,
    BC3,
    BC3_SRGB,
    BC4,
    BC5,
    BC6H,
    BC7,
    BC7_SRGB,
};

enum class TextureType {
    TEXTURE_1D,
    TEXTURE_2D,
    TEXTURE_3D,
    TEXTURE_CUBE,
};

enum class TextureFilter {
    NEAREST,
    LINEAR,
    NEAREST_MIPMAP_NEAREST,
    LINEAR_MIPMAP_NEAREST,
    NEAREST_MIPMAP_LINEAR,
    LINEAR_MIPMAP_LINEAR,
};

enum class TextureWrap {
    REPEAT,
    CLAMP_TO_EDGE,
    CLAMP_TO_BORDER,
    MIRROR_REPEAT,
};

struct Texture {
    uint64_t id = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 1;
    uint32_t mip_levels = 1;
    TextureFormat format = TextureFormat::RGBA8;
    TextureType type = TextureType::TEXTURE_2D;
    void* handle = nullptr;
    
    [[nodiscard]] bool is_valid() const { return id != 0; }
};

// ============================================================================
// Sampler
// ============================================================================

struct Sampler {
    TextureFilter min_filter = TextureFilter::LINEAR_MIPMAP_LINEAR;
    TextureFilter mag_filter = TextureFilter::LINEAR;
    TextureFilter mip_filter = TextureFilter::LINEAR;
    TextureWrap wrap_u = TextureWrap::CLAMP_TO_EDGE;
    TextureWrap wrap_v = TextureWrap::CLAMP_TO_EDGE;
    TextureWrap wrap_w = TextureWrap::CLAMP_TO_EDGE;
    float lod_bias = 0.0f;
    float lod_min = 0.0f;
    float lod_max = 16.0f;
    bool anisotropy_enabled = true;
    float max_anisotropy = 16.0f;
};

// ============================================================================
// Font
// ============================================================================

struct FontGlyph {
    uint32_t codepoint;
    float advance_x;
    float advance_y;
    float bearing_x;
    float bearing_y;
    TextureRegion region;
    
    struct TextureRegion {
        float u, v;
        float width, height;
    };
};

struct Font {
    std::string name;
    std::string_view style;
    float size = 16.0f;
    float line_height = 1.2f;
    float ascender = 0.9f;
    float descender = -0.2f;
    std::vector<FontGlyph> glyphs;
    Texture atlas;
    
    [[nodiscard]] const FontGlyph* get_glyph(uint32_t codepoint) const;
};

// ============================================================================
// Render Pass
// ============================================================================

struct RenderPassConfig {
    std::optional<Texture> color_attachment;
    std::optional<Texture> depth_attachment;
    std::optional<Texture> stencil_attachment;
    
    // Load ops
    enum class LoadOp {
        DONT_CARE,
        LOAD,
        CLEAR,
    };
    
    LoadOp color_load = LoadOp::CLEAR;
    LoadOp depth_load = LoadOp::DONT_CARE;
    LoadOp stencil_load = LoadOp::DONT_CARE;
    
    // Store ops
    enum class StoreOp {
        DONT_CARE,
        STORE,
    };
    
    StoreOp color_store = StoreOp::STORE;
    StoreOp depth_store = StoreOp::DONT_CARE;
    StoreOp stencil_store = StoreOp::DONT_CARE;
    
    // Clear colors
    std::array<float, 4> clear_color = {0.0f, 0.0f, 0.0f, 1.0f};
    float clear_depth = 1.0f;
    uint8_t clear_stencil = 0;
};

// ============================================================================
// Command Buffer
// ============================================================================

class CommandBuffer {
public:
    virtual ~CommandBuffer() = default;
    
    // Begin command buffer
    virtual void begin() = 0;
    virtual void end() = 0;
    
    // Render pass
    virtual void begin_render_pass(const RenderPassConfig& config) = 0;
    virtual void end_render_pass() = 0;
    
    // Pipeline
    virtual void set_pipeline(const PipelineState& state) = 0;
    virtual void set_vertex_layout(const VertexLayout& layout) = 0;
    virtual void set_shader_program(const ShaderProgram& program) = 0;
    
    // Buffers
    virtual void set_vertex_buffer(const Buffer& buffer, size_t offset = 0) = 0;
    virtual void set_index_buffer(const Buffer& buffer, size_t offset = 0) = 0;
    virtual void set_uniform_buffer(const Buffer& buffer, size_t offset, uint32_t binding) = 0;
    
    // Textures
    virtual void set_texture(const Texture& texture, const Sampler& sampler, uint32_t binding) = 0;
    
    // Drawing
    virtual void draw(uint32_t vertex_count, uint32_t instance_count = 1, 
                     uint32_t first_vertex = 0, uint32_t first_instance = 0) = 0;
    virtual void draw_indexed(uint32_t index_count, uint32_t instance_count = 1,
                             uint32_t first_index = 0, int32_t vertex_offset = 0,
                             uint32_t first_instance = 0) = 0;
    
    // Viewport
    virtual void set_viewport(float x, float y, float width, float height, 
                             float min_depth = 0.0f, float max_depth = 1.0f) = 0;
    
    // Scissor
    virtual void set_scissor(int32_t x, int32_t y, uint32_t width, uint32_t height) = 0;
    
    // Push constants
    template<typename T>
    void set_push_constant(const T& value) {
        set_push_constant_impl(&value, sizeof(T));
    }
    
    virtual void set_push_constant_impl(const void* data, size_t size) = 0;
};

// ============================================================================
// GPU Renderer Interface
// ============================================================================

class GPUContextImpl : public ui::macos_window_controls::GPUContext {
public:
    GPUContextImpl() = default;
    virtual ~GPUContextImpl() = default;
    
    // Initialize renderer
    static Result<std::unique_ptr<GPUContextImpl>> create();
    
    // Window handling
    virtual Result<void> set_window(void* window_handle) = 0;
    virtual void resize(uint32_t width, uint32_t height) = 0;
    virtual void* get_window_handle() const = 0;
    
    // Capabilities
    [[nodiscard]] const GPUCapabilities& capabilities() const { return caps_; }
    
    // Rendering
    virtual void begin_frame() = 0;
    virtual void end_frame() = 0;
    virtual void present() = 0;
    
    // Command buffer
    virtual std::unique_ptr<CommandBuffer> create_command_buffer() = 0;
    virtual void submit(CommandBuffer& cmd) = 0;
    
    // Synchronization
    virtual void wait_idle() = 0;
    
    // Resource creation
    virtual Result<Buffer> create_buffer(size_t size, BufferUsage usage, MemoryUsage memory) = 0;
    virtual Result<Texture> create_texture(uint32_t width, uint32_t height, 
                                          TextureFormat format, TextureType type) = 0;
    virtual Result<Texture> load_texture_from_file(std::string_view path) = 0;
    virtual Result<ShaderProgram> create_shader(const ShaderSource& source, std::string_view name) = 0;
    virtual Result<Font> load_font(std::string_view path, float size) = 0;
    
    // Window controls rendering (from macos_window_controls)
    void drawCircle(float x, float y, float radius, const ui::Color& color, float opacity) override;
    void drawRect(float x, float y, float width, float height, const ui::Color& color) override;
    void drawRoundedRect(float x, float y, float width, float height, float radius, 
                        const ui::Color& color, float opacity) override;
    void drawIcon(std::string_view iconName, float x, float y, float size, 
                  const ui::Color& color) override;
    
    // Text rendering
    virtual void draw_text(const Font& font, std::string_view text, 
                         float x, float y, const ui::Color& color) = 0;
    
protected:
    GPUCapabilities caps_;
    uint32_t window_width_ = 0;
    uint32_t window_height_ = 0;
};

// ============================================================================
// Animation System
// ============================================================================

struct AnimationState {
    float progress = 0.0f;  // 0.0 to 1.0
    float delta_time = 0.016f;  // ~60fps
    
    // Easing functions
    static float ease_linear(float t) { return t; }
    static float ease_in(float t) { return t * t; }
    static float ease_out(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
    static float ease_in_out(float t) { 
        return t < 0.5f ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t);
    }
};

// ============================================================================
// 2D Transform
// ============================================================================

struct Transform2D {
    float translation_x = 0.0f;
    float translation_y = 0.0f;
    float rotation = 0.0f;  // radians
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    
    // Matrix representation
    std::array<float, 16> to_matrix() const;
    
    // Transformations
    void translate(float x, float y);
    void rotate(float radians);
    void scale(float x, float y);
    void reset();
};

// ============================================================================
// Render Queue (for batching)
// ============================================================================

struct RenderItem {
    enum class Type {
        RECT,
        CIRCLE,
        TEXT,
        TEXTURE,
        MESH,
    };
    
    Type type;
    Transform2D transform;
    ui::Color color = ui::ColorPalette::WHITE;
    uint32_t layer = 0;
    
    // Type-specific data
    union {
        struct { float width, height, radius; } rect;
        struct { uint64_t texture_id; } texture;
        struct { uint64_t font_id; std::string_view text; } text;
    } data;
};

class RenderQueue {
public:
    void add(const RenderItem& item);
    void clear();
    void sort();
    
    // Submit to GPU
    void submit(GPUContextImpl& ctx);
    
private:
    std::vector<RenderItem> items_;
};

// ============================================================================
// Main Renderer
// ============================================================================

class Renderer {
public:
    static Result<std::unique_ptr<Renderer>> create();
    
    // Initialize with window
    Result<void> initialize(void* window_handle, uint32_t width, uint32_t height);
    
    // Main loop
    void begin_frame();
    void end_frame();
    void present();
    
    // Get context
    [[nodiscard]] GPUContextImpl& context() { return *context_; }
    
    // Window controls
    ui::macos_window_controls::Container window_controls;
    
    // Window header
    ui::WindowHeader window_header;
    
    // Queue for rendering
    RenderQueue& queue() { return queue_; }
    
    // Resize
    void resize(uint32_t width, uint32_t height);
    
    // Cleanup
    void shutdown();
    
private:
    std::unique_ptr<GPUContextImpl> context_;
    std::unique_ptr<CommandBuffer> command_buffer_;
    RenderQueue queue_;
    bool initialized_ = false;
};

} // namespace veil::ui::renderer

#endif // VEIL_UI_RENDERER_GPU_RENDERER_HPP
