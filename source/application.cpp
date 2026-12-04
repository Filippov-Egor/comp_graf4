#include "application.hpp"

#include <array>
#include <fstream>
#include <vector>
#include <iostream>
#include <cstring>
#include <cmath>
#include <string>
#include <functional>
#include <algorithm>

#include <imgui.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"

namespace application {

// ====================== Данные ======================
struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

// 24 вершины параллелепипеда — нормали + UV по граням
static const std::array<Vertex, 24> box_vertices = {{
    // Задняя (-Z)
    {{-1.0f, -0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {0.0f, 1.0f}},
    {{ 1.0f, -0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {1.0f, 1.0f}},
    {{ 1.0f,  0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {1.0f, 0.0f}},
    {{-1.0f,  0.5f, -0.4f}, { 0.0f,  0.0f, -1.0f}, {0.0f, 0.0f}},

    // Передняя (+Z)
    {{-1.0f, -0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {0.0f, 1.0f}},
    {{ 1.0f, -0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {1.0f, 1.0f}},
    {{ 1.0f,  0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {1.0f, 0.0f}},
    {{-1.0f,  0.5f,  0.4f}, { 0.0f,  0.0f,  1.0f}, {0.0f, 0.0f}},

    // Левая (-X)
    {{-1.0f, -0.5f, -0.4f}, {-1.0f,  0.0f,  0.0f}, {0.0f, 1.0f}},
    {{-1.0f,  0.5f, -0.4f}, {-1.0f,  0.0f,  0.0f}, {0.0f, 0.0f}},
    {{-1.0f,  0.5f,  0.4f}, {-1.0f,  0.0f,  0.0f}, {1.0f, 0.0f}},
    {{-1.0f, -0.5f,  0.4f}, {-1.0f,  0.0f,  0.0f}, {1.0f, 1.0f}},

    // Правая (+X)
    {{ 1.0f, -0.5f, -0.4f}, { 1.0f,  0.0f,  0.0f}, {1.0f, 1.0f}},
    {{ 1.0f, -0.5f,  0.4f}, { 1.0f,  0.0f,  0.0f}, {0.0f, 1.0f}},
    {{ 1.0f,  0.5f,  0.4f}, { 1.0f,  0.0f,  0.0f}, {0.0f, 0.0f}},
    {{ 1.0f,  0.5f, -0.4f}, { 1.0f,  0.0f,  0.0f}, {1.0f, 0.0f}},

    // Нижняя (-Y)
    {{-1.0f, -0.5f, -0.4f}, { 0.0f, -1.0f,  0.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -0.5f, -0.4f}, { 0.0f, -1.0f,  0.0f}, {1.0f, 0.0f}},
    {{ 1.0f, -0.5f,  0.4f}, { 0.0f, -1.0f,  0.0f}, {1.0f, 1.0f}},
    {{-1.0f, -0.5f,  0.4f}, { 0.0f, -1.0f,  0.0f}, {0.0f, 1.0f}},

    // Верхняя (+Y)
    {{-1.0f,  0.5f, -0.4f}, { 0.0f,  1.0f,  0.0f}, {0.0f, 1.0f}},
    {{-1.0f,  0.5f,  0.4f}, { 0.0f,  1.0f,  0.0f}, {0.0f, 0.0f}},
    {{ 1.0f,  0.5f,  0.4f}, { 0.0f,  1.0f,  0.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  0.5f, -0.4f}, { 0.0f,  1.0f,  0.0f}, {1.0f, 1.0f}},
}};

static const std::array<uint16_t, 36> box_indices = {{
     0,  1,  2,   2,  3,  0,
     4,  5,  6,   6,  7,  4,
     8,  9, 10,  10, 11,  8,
    12, 13, 14,  14, 15, 12,
    16, 17, 18,  18, 19, 16,
    20, 21, 22,  22, 23, 20
}};

static const std::array<uint16_t, 24> edge_indices = {{
    0,1, 1,2, 2,3, 3,0,
    4,5, 5,6, 6,7, 7,4,
    0,4, 1,5, 2,6, 3,7
}};

// Пол (квад, лежащий на XZ, нормаль +Y). UV тайлятся.
static const std::array<Vertex, 4> floor_vertices = {{
    {{-8.0f, -0.5f, -8.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
    {{ 8.0f, -0.5f, -8.0f}, {0.0f, 1.0f, 0.0f}, {8.0f, 0.0f}},
    {{ 8.0f, -0.5f,  8.0f}, {0.0f, 1.0f, 0.0f}, {8.0f, 8.0f}},
    {{-8.0f, -0.5f,  8.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 8.0f}},
}};

static const std::array<uint16_t, 6> floor_indices = {{
    0, 1, 2,  2, 3, 0
}};

// ====================== Состояние ======================
struct Camera {
    glm::vec3 position = {0.0f, 2.5f, 8.0f};
    float yaw   = -90.0f;
    float pitch = -15.0f;
    float fov   =  45.0f;
};

static Camera camera;

static glm::vec3 lightDir       = {-0.4f, -1.0f, -0.3f};
static glm::vec3 lightColor     = {1.0f, 0.95f, 0.9f};
static float     lightIntensity = 0.8f;

static glm::vec3 ambientColor     = {0.10f, 0.10f, 0.14f};
static float     ambientIntensity = 0.25f;

static glm::vec3 albedoTint    = {1.0f, 1.0f, 1.0f};
static glm::vec3 specularColor = {1.0f, 1.0f, 1.0f};
static float     shininess     = 64.0f;

// Object transform (main box)
static float rotation_x = 20.0f;
static float rotation_y = 30.0f;
static float rotation_z = 0.0f;
static float scale      = 1.0f;
static float translate_x = 0.0f;
static float translate_y = 0.0f; // box bottom rests on the floor
static float translate_z = 0.0f;

// Non-trivial sampling flag for the MAIN object (controlled via push constants)
static int samplingMode = 0; // 0 = normal UV, 1 = triplanar

// Texture indices for objects
static int mainTextureIndex  = 0;
static int floorTextureIndex = 1;

struct PointLightCPU {
    glm::vec3 position;
    float     intensity;
    glm::vec3 color;
    float     _pad = 0.0f;
};

static constexpr int MAX_POINT_LIGHTS = 2;
static PointLightCPU pointLights[MAX_POINT_LIGHTS] = {
    { {-2.0f, 1.5f,  1.5f}, 3.0f, {1.0f, 0.6f, 0.3f}, 0.0f },
    { { 2.0f, 1.0f, -1.0f}, 2.5f, {0.3f, 0.6f, 1.0f}, 0.0f }
};
static int pointCount = 2;

struct SpotLightCPU {
    glm::vec3 position;
    float     intensity;
    glm::vec3 color;
    float     innerCutoff;
    glm::vec3 direction;
    float     outerCutoff;
};

static constexpr int MAX_SPOT_LIGHTS = 1;
static SpotLightCPU spotLights[MAX_SPOT_LIGHTS] = {
    {
        {0.0f, 3.5f, 0.0f},
        4.0f,
        {0.9f, 0.95f, 1.0f},
        std::cos(glm::radians(12.0f)),
        {0.0f, -1.0f, 0.0f},
        std::cos(glm::radians(25.0f))
    }
};
static int spotCount = 1;

static float spotInnerDeg = 12.0f;
static float spotOuterDeg = 25.0f;

// Shadow mapping controls
static float shadowOrthoSize = 8.0f;
static float shadowDepthBias = 1.25f;
static constexpr uint32_t SHADOW_MAP_SIZE = 2048;

// ====================== Vulkan ресурсы ======================
static VkBuffer       vertex_buffer = VK_NULL_HANDLE;
static VmaAllocation  vertex_alloc  = VK_NULL_HANDLE;
static VkBuffer       index_buffer  = VK_NULL_HANDLE;
static VmaAllocation  index_alloc   = VK_NULL_HANDLE;
static VkBuffer       edge_index_buffer = VK_NULL_HANDLE;
static VmaAllocation  edge_index_alloc  = VK_NULL_HANDLE;

// Offsets inside the combined buffers
static uint32_t box_vertex_offset  = 0;
static uint32_t floor_vertex_offset = 0;
static uint32_t box_index_offset   = 0;
static uint32_t floor_index_offset = 0;
static uint32_t box_index_count    = 0;
static uint32_t floor_index_count  = 0;

struct ModelData {
    glm::mat4 model;
    glm::vec4 albedoTint;
};
static constexpr int MAX_MODELS = 4;
static VkBuffer       dynamic_ubo = VK_NULL_HANDLE;
static VmaAllocation  dynamic_ubo_alloc = VK_NULL_HANDLE;
static void*          dynamic_ubo_mapped = nullptr;
static VkDeviceSize   dynamic_ubo_stride = 256;

struct LightingUBO {
    glm::vec3 lightDir;
    float     lightIntensity;
    glm::vec3 lightColor;
    float     ambientIntensity;
    glm::vec3 ambientColor;
    float     shininess;
    glm::vec3 specularColor;
    float     _pad0;
    glm::vec3 viewPos;
    int       pointCount;
    int       spotCount;
    float     _pad1;
    float     _pad2;
    float     _pad3;
};
static VkBuffer       lighting_ubo = VK_NULL_HANDLE;
static VmaAllocation  lighting_ubo_alloc = VK_NULL_HANDLE;
static void*          lighting_ubo_mapped = nullptr;

static VkBuffer       point_ssbo = VK_NULL_HANDLE;
static VmaAllocation  point_ssbo_alloc = VK_NULL_HANDLE;
static void*          point_ssbo_mapped = nullptr;

static VkBuffer       spot_ssbo = VK_NULL_HANDLE;
static VmaAllocation  spot_ssbo_alloc = VK_NULL_HANDLE;
static void*          spot_ssbo_mapped = nullptr;

struct Texture {
    VkImage        image = VK_NULL_HANDLE;
    VmaAllocation  alloc = VK_NULL_HANDLE;
    VkImageView    view  = VK_NULL_HANDLE;
    VkSampler      sampler = VK_NULL_HANDLE;
    int            width = 0;
    int            height = 0;
    std::string    name;
};

static std::vector<Texture> textures;

// Shadow map resources (depth image sampled by the main fragment shader)
static VkImage shadow_image = VK_NULL_HANDLE;
static VmaAllocation shadow_image_alloc = VK_NULL_HANDLE;
static VkImageView shadow_image_view = VK_NULL_HANDLE;
static VkSampler shadow_sampler = VK_NULL_HANDLE;
static VkPipeline shadow_pipeline = VK_NULL_HANDLE;
static VkPipelineLayout shadow_pipeline_layout = VK_NULL_HANDLE;
static VkShaderModule shadow_vert_module = VK_NULL_HANDLE;
static bool shadow_image_initialized = false;

static VkDescriptorSetLayout descriptor_set_layout = VK_NULL_HANDLE;
static VkDescriptorPool      descriptor_pool       = VK_NULL_HANDLE;
// One descriptor set per texture (avoids updating a set while command buffer is recording)
static std::vector<VkDescriptorSet> descriptor_sets;

static VkShaderModule vert_module = VK_NULL_HANDLE;
static VkShaderModule frag_module = VK_NULL_HANDLE;
static VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
static VkPipeline       pipeline        = VK_NULL_HANDLE;
static VkPipeline       pipeline_wire   = VK_NULL_HANDLE;

// ====================== Helpers ======================
static std::vector<char> readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("failed to open file: " + filename);
    }
    size_t size = file.tellg();
    std::vector<char> buffer(size);
    file.seekg(0);
    file.read(buffer.data(), size);
    return buffer;
}

static VkShaderModule createShaderModule(const std::vector<char>& code) {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule module;
    if (vkCreateShaderModule(graphics::internal::context.device, &info, nullptr, &module) != VK_SUCCESS) {
        throw std::runtime_error("failed to create shader module");
    }
    return module;
}

static void executeOneTimeCommands(std::function<void(VkCommandBuffer)> func) {
    auto& ctx = graphics::internal::context;

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    poolInfo.queueFamilyIndex = ctx.graphics_queue_index;

    VkCommandPool tempPool;
    vkCreateCommandPool(ctx.device, &poolInfo, nullptr, &tempPool);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = tempPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer cmd;
    vkAllocateCommandBuffers(ctx.device, &allocInfo, &cmd);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &beginInfo);

    func(cmd);

    vkEndCommandBuffer(cmd);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;

    vkQueueSubmit(ctx.graphics_queue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(ctx.graphics_queue);

    vkFreeCommandBuffers(ctx.device, tempPool, 1, &cmd);
    vkDestroyCommandPool(ctx.device, tempPool, nullptr);
}

static void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memUsage,
                         VkBuffer& buffer, VmaAllocation& allocation, void** mapped = nullptr) {
    auto& ctx = graphics::internal::context;

    VkBufferCreateInfo bufInfo{};
    bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufInfo.size = size;
    bufInfo.usage = usage;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = memUsage;
    if (mapped) {
        allocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
    }

    VmaAllocationInfo out{};
    if (vmaCreateBuffer(ctx.allocator, &bufInfo, &allocInfo, &buffer, &allocation, &out) != VK_SUCCESS) {
        throw std::runtime_error("failed to create buffer");
    }
    if (mapped) {
        *mapped = out.pMappedData;
    }
}

static void copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize size) {
    executeOneTimeCommands([&](VkCommandBuffer cmd) {
        VkBufferCopy copyRegion{};
        copyRegion.size = size;
        vkCmdCopyBuffer(cmd, src, dst, 1, &copyRegion);
    });
}

static void transitionImageLayout(VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout) {
    executeOneTimeCommands([&](VkCommandBuffer cmd) {
        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = oldLayout;
        barrier.newLayout = newLayout;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;

        VkPipelineStageFlags sourceStage;
        VkPipelineStageFlags destinationStage;

        if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        } else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        } else {
            throw std::runtime_error("unsupported layout transition");
        }

        vkCmdPipelineBarrier(cmd, sourceStage, destinationStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    });
}

static void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
    executeOneTimeCommands([&](VkCommandBuffer cmd) {
        VkBufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;
        region.imageOffset = {0, 0, 0};
        region.imageExtent = {width, height, 1};

        vkCmdCopyBufferToImage(cmd, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    });
}

static Texture loadTexture(const std::string& path, const std::string& name) {
    auto& ctx = graphics::internal::context;

    int texWidth, texHeight, texChannels;
    stbi_uc* pixels = stbi_load(path.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
    if (!pixels) {
        throw std::runtime_error("failed to load texture image: " + path);
    }

    VkDeviceSize imageSize = texWidth * texHeight * 4;

    VkBuffer stagingBuffer;
    VmaAllocation stagingAlloc;
    createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY,
                 stagingBuffer, stagingAlloc);

    void* data;
    vmaMapMemory(ctx.allocator, stagingAlloc, &data);
    memcpy(data, pixels, static_cast<size_t>(imageSize));
    vmaUnmapMemory(ctx.allocator, stagingAlloc);
    stbi_image_free(pixels);

    Texture tex;
    tex.width = texWidth;
    tex.height = texHeight;
    tex.name = name;

    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = texWidth;
    imageInfo.extent.height = texHeight;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;

    if (vmaCreateImage(ctx.allocator, &imageInfo, &allocInfo, &tex.image, &tex.alloc, nullptr) != VK_SUCCESS) {
        throw std::runtime_error("failed to create texture image");
    }

    transitionImageLayout(tex.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(stagingBuffer, tex.image, texWidth, texHeight);
    transitionImageLayout(tex.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vmaDestroyBuffer(ctx.allocator, stagingBuffer, stagingAlloc);

    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = tex.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    if (vkCreateImageView(ctx.device, &viewInfo, nullptr, &tex.view) != VK_SUCCESS) {
        throw std::runtime_error("failed to create texture image view");
    }

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_NEAREST;
    samplerInfo.minFilter = VK_FILTER_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (vkCreateSampler(ctx.device, &samplerInfo, nullptr, &tex.sampler) != VK_SUCCESS) {
        throw std::runtime_error("failed to create texture sampler");
    }

    return tex;
}

static void createBuffers() {
    auto& ctx = graphics::internal::context;

    // ---- Combined vertex buffer: box + floor ----
    {
        std::vector<Vertex> allVerts;
        allVerts.insert(allVerts.end(), box_vertices.begin(), box_vertices.end());
        floor_vertex_offset = static_cast<uint32_t>(allVerts.size());
        allVerts.insert(allVerts.end(), floor_vertices.begin(), floor_vertices.end());

        VkDeviceSize size = sizeof(Vertex) * allVerts.size();

        VkBuffer staging;
        VmaAllocation stagingAlloc;
        createBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, staging, stagingAlloc);

        void* data;
        vmaMapMemory(ctx.allocator, stagingAlloc, &data);
        memcpy(data, allVerts.data(), size);
        vmaUnmapMemory(ctx.allocator, stagingAlloc);

        createBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                     VMA_MEMORY_USAGE_GPU_ONLY, vertex_buffer, vertex_alloc);

        copyBuffer(staging, vertex_buffer, size);
        vmaDestroyBuffer(ctx.allocator, staging, stagingAlloc);
    }

    // ---- Combined index buffer: box + floor ----
    {
        std::vector<uint16_t> allIndices;
        allIndices.insert(allIndices.end(), box_indices.begin(), box_indices.end());
        box_index_count = static_cast<uint32_t>(box_indices.size());
        floor_index_offset = static_cast<uint32_t>(allIndices.size());
        // floor indices need base vertex offset applied when drawing via vkCmdDrawIndexed firstIndex
        // We store raw local indices; baseVertex will be set at draw time.
        allIndices.insert(allIndices.end(), floor_indices.begin(), floor_indices.end());
        floor_index_count = static_cast<uint32_t>(floor_indices.size());

        VkDeviceSize size = sizeof(uint16_t) * allIndices.size();

        VkBuffer staging;
        VmaAllocation stagingAlloc;
        createBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, staging, stagingAlloc);

        void* data;
        vmaMapMemory(ctx.allocator, stagingAlloc, &data);
        memcpy(data, allIndices.data(), size);
        vmaUnmapMemory(ctx.allocator, stagingAlloc);

        createBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                     VMA_MEMORY_USAGE_GPU_ONLY, index_buffer, index_alloc);

        copyBuffer(staging, index_buffer, size);
        vmaDestroyBuffer(ctx.allocator, staging, stagingAlloc);
    }

    // ---- Edge index buffer (only for box) ----
    {
        VkDeviceSize size = sizeof(edge_indices);

        VkBuffer staging;
        VmaAllocation stagingAlloc;
        createBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, staging, stagingAlloc);

        void* data;
        vmaMapMemory(ctx.allocator, stagingAlloc, &data);
        memcpy(data, edge_indices.data(), size);
        vmaUnmapMemory(ctx.allocator, stagingAlloc);

        createBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                     VMA_MEMORY_USAGE_GPU_ONLY, edge_index_buffer, edge_index_alloc);

        copyBuffer(staging, edge_index_buffer, size);
        vmaDestroyBuffer(ctx.allocator, staging, stagingAlloc);
    }

    // ---- Dynamic UBO ----
    {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(ctx.physical_device, &props);
        dynamic_ubo_stride = (sizeof(ModelData) + props.limits.minUniformBufferOffsetAlignment - 1)
                             & ~(props.limits.minUniformBufferOffsetAlignment - 1);

        VkDeviceSize totalSize = dynamic_ubo_stride * MAX_MODELS;
        createBuffer(totalSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU,
                     dynamic_ubo, dynamic_ubo_alloc, &dynamic_ubo_mapped);
    }

    // ---- Lighting UBO ----
    createBuffer(sizeof(LightingUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU,
                 lighting_ubo, lighting_ubo_alloc, &lighting_ubo_mapped);

    // ---- Point / Spot SSBOs ----
    createBuffer(sizeof(PointLightCPU) * MAX_POINT_LIGHTS, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                 VMA_MEMORY_USAGE_CPU_TO_GPU, point_ssbo, point_ssbo_alloc, &point_ssbo_mapped);
    createBuffer(sizeof(SpotLightCPU) * MAX_SPOT_LIGHTS, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                 VMA_MEMORY_USAGE_CPU_TO_GPU, spot_ssbo, spot_ssbo_alloc, &spot_ssbo_mapped);
}

static void createTextures() {
    textures.push_back(loadTexture("textures/sample.png", "sample.png"));
    textures.push_back(loadTexture("textures/brick.png",  "brick.png"));
}


static void createShadowResources() {
    auto& ctx = graphics::internal::context;

    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = ctx.depth_format;
    imageInfo.extent = {SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;
    if (vmaCreateImage(ctx.allocator, &imageInfo, &allocInfo,
                       &shadow_image, &shadow_image_alloc, nullptr) != VK_SUCCESS) {
        throw std::runtime_error("failed to create shadow map image");
    }

    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = shadow_image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = ctx.depth_format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;
    if (vkCreateImageView(ctx.device, &viewInfo, nullptr, &shadow_image_view) != VK_SUCCESS) {
        throw std::runtime_error("failed to create shadow map image view");
    }

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_NEAREST;
    samplerInfo.minFilter = VK_FILTER_NEAREST;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    samplerInfo.compareEnable = VK_TRUE;
    samplerInfo.compareOp = VK_COMPARE_OP_LESS;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;
    if (vkCreateSampler(ctx.device, &samplerInfo, nullptr, &shadow_sampler) != VK_SUCCESS) {
        throw std::runtime_error("failed to create shadow comparison sampler");
    }
}

static void writeDescriptorSet(VkDescriptorSet set, int texIndex) {
    auto& ctx = graphics::internal::context;
    if (textures.empty() || texIndex < 0 || texIndex >= static_cast<int>(textures.size())) return;

    const Texture& tex = textures[texIndex];

    VkDescriptorBufferInfo modelInfo{};
    modelInfo.buffer = dynamic_ubo;
    modelInfo.offset = 0;
    modelInfo.range = sizeof(ModelData);

    VkDescriptorBufferInfo lightingInfo{};
    lightingInfo.buffer = lighting_ubo;
    lightingInfo.offset = 0;
    lightingInfo.range = sizeof(LightingUBO);

    VkDescriptorBufferInfo pointInfo{};
    pointInfo.buffer = point_ssbo;
    pointInfo.offset = 0;
    pointInfo.range = sizeof(PointLightCPU) * MAX_POINT_LIGHTS;

    VkDescriptorBufferInfo spotInfo{};
    spotInfo.buffer = spot_ssbo;
    spotInfo.offset = 0;
    spotInfo.range = sizeof(SpotLightCPU) * MAX_SPOT_LIGHTS;

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView = tex.view;
    imageInfo.sampler = tex.sampler;

    VkDescriptorImageInfo shadowInfo{};
    shadowInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    shadowInfo.imageView = shadow_image_view;
    shadowInfo.sampler = shadow_sampler;

    VkWriteDescriptorSet writes[6]{};

    writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[0].dstSet = set;
    writes[0].dstBinding = 0;
    writes[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    writes[0].descriptorCount = 1;
    writes[0].pBufferInfo = &modelInfo;

    writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[1].dstSet = set;
    writes[1].dstBinding = 1;
    writes[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    writes[1].descriptorCount = 1;
    writes[1].pBufferInfo = &lightingInfo;

    writes[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[2].dstSet = set;
    writes[2].dstBinding = 2;
    writes[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[2].descriptorCount = 1;
    writes[2].pBufferInfo = &pointInfo;

    writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[3].dstSet = set;
    writes[3].dstBinding = 3;
    writes[3].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[3].descriptorCount = 1;
    writes[3].pBufferInfo = &spotInfo;

    writes[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[4].dstSet = set;
    writes[4].dstBinding = 4;
    writes[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[4].descriptorCount = 1;
    writes[4].pImageInfo = &imageInfo;

    writes[5].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[5].dstSet = set;
    writes[5].dstBinding = 5;
    writes[5].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[5].descriptorCount = 1;
    writes[5].pImageInfo = &shadowInfo;

    vkUpdateDescriptorSets(ctx.device, 6, writes, 0, nullptr);
}

static void createDescriptors() {
    auto& ctx = graphics::internal::context;

    VkDescriptorSetLayoutBinding bindings[6]{};

    bindings[0].binding = 0;
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[1].binding = 1;
    bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[2].binding = 2;
    bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    bindings[2].descriptorCount = 1;
    bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[3].binding = 3;
    bindings[3].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    bindings[3].descriptorCount = 1;
    bindings[3].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[4].binding = 4;
    bindings[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[4].descriptorCount = 1;
    bindings[4].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[5].binding = 5;
    bindings[5].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[5].descriptorCount = 1;
    bindings[5].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 6;
    layoutInfo.pBindings = bindings;

    if (vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, nullptr, &descriptor_set_layout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create descriptor set layout");
    }

    const uint32_t setCount = static_cast<uint32_t>(std::max<size_t>(1, textures.size()));

    VkDescriptorPoolSize poolSizes[4]{};
    poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    poolSizes[0].descriptorCount = setCount;
    poolSizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSizes[1].descriptorCount = setCount;
    poolSizes[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    poolSizes[2].descriptorCount = setCount * 2;
    poolSizes[3].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSizes[3].descriptorCount = setCount * 2;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 4;
    poolInfo.pPoolSizes = poolSizes;
    poolInfo.maxSets = setCount;

    if (vkCreateDescriptorPool(ctx.device, &poolInfo, nullptr, &descriptor_pool) != VK_SUCCESS) {
        throw std::runtime_error("failed to create descriptor pool");
    }

    // One set per texture
    descriptor_sets.resize(setCount);
    std::vector<VkDescriptorSetLayout> layouts(setCount, descriptor_set_layout);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = descriptor_pool;
    allocInfo.descriptorSetCount = setCount;
    allocInfo.pSetLayouts = layouts.data();

    if (vkAllocateDescriptorSets(ctx.device, &allocInfo, descriptor_sets.data()) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate descriptor sets");
    }

    for (uint32_t i = 0; i < setCount; ++i) {
        writeDescriptorSet(descriptor_sets[i], static_cast<int>(i));
    }
}

static void createPipeline() {
    auto& ctx = graphics::internal::context;

    auto vertCode = readFile("shaders/cube.vert.spv");
    auto fragCode = readFile("shaders/cube.frag.spv");
    vert_module = createShaderModule(vertCode);
    frag_module = createShaderModule(fragCode);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert_module;
    stages[0].pName = "main";

    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag_module;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0].location = 0;
    attrs[0].binding = 0;
    attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset = offsetof(Vertex, pos);

    attrs[1].location = 1;
    attrs[1].binding = 0;
    attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset = offsetof(Vertex, normal);

    attrs[2].location = 2;
    attrs[2].binding = 0;
    attrs[2].format = VK_FORMAT_R32G32_SFLOAT;
    attrs[2].offset = offsetof(Vertex, texCoord);

    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset = 0;
    pushRange.size = sizeof(glm::mat4) * 2;

    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptor_set_layout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;

    if (vkCreatePipelineLayout(ctx.device, &layoutInfo, nullptr, &pipeline_layout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout");
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = pipeline_layout;
    pipelineInfo.renderPass = ctx.render_pass;
    pipelineInfo.subpass = 0;

    if (vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline) != VK_SUCCESS) {
        throw std::runtime_error("failed to create graphics pipeline");
    }


    // Shadow depth-only pipeline. Dynamic rendering replaces VkRenderPass/VkFramebuffer.
    {
        auto shadowCode = readFile("shaders/shadow.vert.spv");
        shadow_vert_module = createShaderModule(shadowCode);

        VkPipelineShaderStageCreateInfo shadowStage{};
        shadowStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shadowStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        shadowStage.module = shadow_vert_module;
        shadowStage.pName = "main";

        VkPushConstantRange shadowPush{};
        shadowPush.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        shadowPush.offset = 0;
        shadowPush.size = sizeof(glm::mat4);

        VkPipelineLayoutCreateInfo shadowLayoutInfo{};
        shadowLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        shadowLayoutInfo.setLayoutCount = 1;
        shadowLayoutInfo.pSetLayouts = &descriptor_set_layout;
        shadowLayoutInfo.pushConstantRangeCount = 1;
        shadowLayoutInfo.pPushConstantRanges = &shadowPush;
        if (vkCreatePipelineLayout(ctx.device, &shadowLayoutInfo, nullptr,
                                   &shadow_pipeline_layout) != VK_SUCCESS) {
            throw std::runtime_error("failed to create shadow pipeline layout");
        }

        VkPipelineVertexInputStateCreateInfo shadowVertexInput = vertexInput;
        VkPipelineInputAssemblyStateCreateInfo shadowInputAssembly = inputAssembly;
        VkPipelineRasterizationStateCreateInfo shadowRasterizer = rasterizer;
        shadowRasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        shadowRasterizer.cullMode = VK_CULL_MODE_NONE;
        shadowRasterizer.depthBiasEnable = VK_TRUE;
        shadowRasterizer.lineWidth = 1.0f;

        VkPipelineDepthStencilStateCreateInfo shadowDepth{};
        shadowDepth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        shadowDepth.depthTestEnable = VK_TRUE;
        shadowDepth.depthWriteEnable = VK_TRUE;
        shadowDepth.depthCompareOp = VK_COMPARE_OP_LESS;

        VkPipelineViewportStateCreateInfo shadowViewport = viewportState;
        VkPipelineColorBlendStateCreateInfo shadowBlend{};
        shadowBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;

        VkDynamicState shadowDynamicStates[] = {
            VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS
        };
        VkPipelineDynamicStateCreateInfo shadowDynamic{};
        shadowDynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        shadowDynamic.dynamicStateCount = 3;
        shadowDynamic.pDynamicStates = shadowDynamicStates;

        VkPipelineRenderingCreateInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        renderingInfo.depthAttachmentFormat = ctx.depth_format;

        VkGraphicsPipelineCreateInfo shadowPipelineInfo{};
        shadowPipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        shadowPipelineInfo.pNext = &renderingInfo;
        shadowPipelineInfo.stageCount = 1;
        shadowPipelineInfo.pStages = &shadowStage;
        shadowPipelineInfo.pVertexInputState = &shadowVertexInput;
        shadowPipelineInfo.pInputAssemblyState = &shadowInputAssembly;
        shadowPipelineInfo.pViewportState = &shadowViewport;
        shadowPipelineInfo.pRasterizationState = &shadowRasterizer;
        shadowPipelineInfo.pMultisampleState = &multisampling;
        shadowPipelineInfo.pDepthStencilState = &shadowDepth;
        shadowPipelineInfo.pColorBlendState = &shadowBlend;
        shadowPipelineInfo.pDynamicState = &shadowDynamic;
        shadowPipelineInfo.layout = shadow_pipeline_layout;
        shadowPipelineInfo.renderPass = VK_NULL_HANDLE;
        if (vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &shadowPipelineInfo,
                                      nullptr, &shadow_pipeline) != VK_SUCCESS) {
            throw std::runtime_error("failed to create shadow graphics pipeline");
        }
    }

    // Wireframe
    rasterizer.polygonMode = VK_POLYGON_MODE_LINE;
    rasterizer.lineWidth = 1.5f;

    VkPipelineInputAssemblyStateCreateInfo inputAssemblyWire = inputAssembly;
    inputAssemblyWire.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;

    pipelineInfo.pInputAssemblyState = &inputAssemblyWire;
    pipelineInfo.pRasterizationState = &rasterizer;

    if (vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline_wire) != VK_SUCCESS) {
        throw std::runtime_error("failed to create wireframe pipeline");
    }
}

// ====================== Public API ======================
bool initialize() {
    try {
        createBuffers();
        createTextures();
        createShadowResources();
        createDescriptors();
        createPipeline();
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize application: " << e.what() << std::endl;
        return false;
    }
    return true;
}

void shutdown() {
    auto& ctx = graphics::internal::context;
    vkQueueWaitIdle(ctx.graphics_queue);

    if (shadow_pipeline) vkDestroyPipeline(ctx.device, shadow_pipeline, nullptr);
    if (shadow_pipeline_layout) vkDestroyPipelineLayout(ctx.device, shadow_pipeline_layout, nullptr);
    if (shadow_vert_module) vkDestroyShaderModule(ctx.device, shadow_vert_module, nullptr);
    if (shadow_sampler) vkDestroySampler(ctx.device, shadow_sampler, nullptr);
    if (shadow_image_view) vkDestroyImageView(ctx.device, shadow_image_view, nullptr);
    if (shadow_image) vmaDestroyImage(ctx.allocator, shadow_image, shadow_image_alloc);

    if (pipeline) vkDestroyPipeline(ctx.device, pipeline, nullptr);
    if (pipeline_wire) vkDestroyPipeline(ctx.device, pipeline_wire, nullptr);
    if (pipeline_layout) vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
    if (vert_module) vkDestroyShaderModule(ctx.device, vert_module, nullptr);
    if (frag_module) vkDestroyShaderModule(ctx.device, frag_module, nullptr);

    if (descriptor_pool) vkDestroyDescriptorPool(ctx.device, descriptor_pool, nullptr);
    if (descriptor_set_layout) vkDestroyDescriptorSetLayout(ctx.device, descriptor_set_layout, nullptr);

    for (auto& t : textures) {
        if (t.sampler) vkDestroySampler(ctx.device, t.sampler, nullptr);
        if (t.view) vkDestroyImageView(ctx.device, t.view, nullptr);
        if (t.image) vmaDestroyImage(ctx.allocator, t.image, t.alloc);
    }
    textures.clear();

    if (dynamic_ubo) vmaDestroyBuffer(ctx.allocator, dynamic_ubo, dynamic_ubo_alloc);
    if (lighting_ubo) vmaDestroyBuffer(ctx.allocator, lighting_ubo, lighting_ubo_alloc);
    if (point_ssbo) vmaDestroyBuffer(ctx.allocator, point_ssbo, point_ssbo_alloc);
    if (spot_ssbo) vmaDestroyBuffer(ctx.allocator, spot_ssbo, spot_ssbo_alloc);
    if (vertex_buffer) vmaDestroyBuffer(ctx.allocator, vertex_buffer, vertex_alloc);
    if (index_buffer)  vmaDestroyBuffer(ctx.allocator, index_buffer, index_alloc);
    if (edge_index_buffer) vmaDestroyBuffer(ctx.allocator, edge_index_buffer, edge_index_alloc);
}

void update([[maybe_unused]] double time) {
    ImGui::Begin("Lab 4 - Shadow Mapping");

    if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat3("Position##cam", &camera.position.x, -15.0f, 15.0f);
        ImGui::SliderFloat("Yaw##cam",   &camera.yaw,   -180.0f, 180.0f);
        ImGui::SliderFloat("Pitch##cam", &camera.pitch,  -89.0f,  89.0f);
        ImGui::SliderFloat("FOV##cam",   &camera.fov,    15.0f, 120.0f);
    }

    if (ImGui::CollapsingHeader("Main Object Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Rotation X", &rotation_x, -180.0f, 180.0f);
        ImGui::SliderFloat("Rotation Y", &rotation_y, -180.0f, 180.0f);
        ImGui::SliderFloat("Rotation Z", &rotation_z, -180.0f, 180.0f);
        ImGui::SliderFloat("Scale",      &scale,        0.1f,   3.0f);
        ImGui::SliderFloat("Translate X", &translate_x, -5.0f, 5.0f);
        ImGui::SliderFloat("Translate Y", &translate_y, -1.0f, 5.0f);
        ImGui::SliderFloat("Translate Z", &translate_z, -5.0f, 5.0f);
    }

    if (ImGui::CollapsingHeader("Textures", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (!textures.empty()) {
            std::vector<const char*> names;
            for (auto& t : textures) names.push_back(t.name.c_str());

            ImGui::Combo("Main object texture", &mainTextureIndex, names.data(), static_cast<int>(names.size()));
            ImGui::Combo("Floor texture", &floorTextureIndex, names.data(), static_cast<int>(names.size()));
        }
        ImGui::ColorEdit3("Albedo Tint (main)", &albedoTint.x);

        bool triplanar = (samplingMode != 0);
        if (ImGui::Checkbox("Triplanar sampling (non-trivial)", &triplanar)) {
            samplingMode = triplanar ? 1 : 0;
        }
        ImGui::TextDisabled("Triplanar = world-space projection, very different look");
    }

    if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat3("Direction##dir", &lightDir.x, -1.0f, 1.0f);
        ImGui::TextDisabled("This directional light controls the shadow map.");
        ImGui::ColorEdit3("Color##dir", &lightColor.x);
        ImGui::SliderFloat("Intensity##dir", &lightIntensity, 0.0f, 5.0f);
    }

    if (ImGui::CollapsingHeader("Shadow Mapping", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Orthographic projection half-size", &shadowOrthoSize, 2.0f, 20.0f);
        ImGui::SliderFloat("Depth bias", &shadowDepthBias, 0.0f, 5.0f);
        ImGui::Text("Shadow map: %u x %u", SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
        ImGui::TextDisabled("Point and spot lights illuminate objects but do not cast shadows.");
    }

    if (ImGui::CollapsingHeader("Ambient", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Color##amb", &ambientColor.x);
        ImGui::SliderFloat("Intensity##amb", &ambientIntensity, 0.0f, 1.0f);
    }

    if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Specular##mat", &specularColor.x);
        ImGui::SliderFloat("Shininess##mat", &shininess, 1.0f, 256.0f);
    }

    if (ImGui::CollapsingHeader("Point Lights", ImGuiTreeNodeFlags_DefaultOpen)) {
        for (int i = 0; i < pointCount; ++i) {
            ImGui::PushID(i);
            ImGui::Text("Point Light %d", i);
            ImGui::SliderFloat3("Position", &pointLights[i].position.x, -5.0f, 5.0f);
            ImGui::ColorEdit3("Color", &pointLights[i].color.x);
            ImGui::SliderFloat("Intensity", &pointLights[i].intensity, 0.0f, 10.0f);
            ImGui::Separator();
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("Spot Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat3("Position##spot", &spotLights[0].position.x, -5.0f, 5.0f);
        ImGui::SliderFloat3("Direction##spot", &spotLights[0].direction.x, -1.0f, 1.0f);
        ImGui::ColorEdit3("Color##spot", &spotLights[0].color.x);
        ImGui::SliderFloat("Intensity##spot", &spotLights[0].intensity, 0.0f, 15.0f);

        if (ImGui::SliderFloat("Inner Angle (deg)", &spotInnerDeg, 1.0f, 45.0f)) {
            spotLights[0].innerCutoff = std::cos(glm::radians(spotInnerDeg));
        }
        if (ImGui::SliderFloat("Outer Angle (deg)", &spotOuterDeg, 5.0f, 60.0f)) {
            if (spotOuterDeg < spotInnerDeg) spotOuterDeg = spotInnerDeg + 1.0f;
            spotLights[0].outerCutoff = std::cos(glm::radians(spotOuterDeg));
        }
    }

    ImGui::End();
}

void render(const graphics::internal::FrameData& fd) {
    auto& ctx = graphics::internal::context;

    // ===== Update Lighting UBO =====
    LightingUBO lubo{};
    lubo.lightDir         = glm::length(lightDir) > 0.001f ? glm::normalize(lightDir) : glm::vec3(-0.4f, -1.0f, -0.3f);
    lubo.lightIntensity   = lightIntensity;
    lubo.lightColor       = lightColor;
    lubo.ambientIntensity = ambientIntensity;
    lubo.ambientColor     = ambientColor;
    lubo.shininess        = shininess;
    lubo.specularColor    = specularColor;
    lubo.viewPos          = camera.position;
    lubo.pointCount       = pointCount;
    lubo.spotCount        = spotCount;
    memcpy(lighting_ubo_mapped, &lubo, sizeof(lubo));

    memcpy(point_ssbo_mapped, pointLights, sizeof(PointLightCPU) * pointCount);
    memcpy(spot_ssbo_mapped,  spotLights,  sizeof(SpotLightCPU)  * spotCount);

    // ===== Model matrices =====
    // Slot 0 = main box
    glm::mat4 modelBox = glm::mat4(1.0f);
    modelBox = glm::translate(modelBox, glm::vec3(translate_x, translate_y, translate_z));
    modelBox = glm::rotate(modelBox, glm::radians(rotation_x), glm::vec3(1, 0, 0));
    modelBox = glm::rotate(modelBox, glm::radians(rotation_y), glm::vec3(0, 1, 0));
    modelBox = glm::rotate(modelBox, glm::radians(rotation_z), glm::vec3(0, 0, 1));
    modelBox = glm::scale(modelBox, glm::vec3(scale));

    ModelData* slot0 = reinterpret_cast<ModelData*>(static_cast<char*>(dynamic_ubo_mapped) + 0 * dynamic_ubo_stride);
    slot0->model = modelBox;
    slot0->albedoTint = glm::vec4(albedoTint, static_cast<float>(samplingMode));

    // Slot 1 = floor (identity)
    ModelData* slot1 = reinterpret_cast<ModelData*>(static_cast<char*>(dynamic_ubo_mapped) + 1 * dynamic_ubo_stride);
    slot1->model = glm::mat4(1.0f);
    slot1->albedoTint = glm::vec4(1.0f, 1.0f, 1.0f, 0.0f);

    // Directional-light camera: orthographic projection is appropriate for sunlight.
    glm::vec3 sunDirection = glm::length(lightDir) > 0.001f
        ? glm::normalize(lightDir) : glm::vec3(-0.4f, -1.0f, -0.3f);
    glm::vec3 lightPosition = -sunDirection * 12.0f;
    glm::vec3 lightUp = std::abs(glm::dot(sunDirection, glm::vec3(0.0f, 1.0f, 0.0f))) > 0.98f
        ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    glm::mat4 lightView = glm::lookAt(lightPosition, glm::vec3(0.0f), lightUp);
    glm::mat4 lightProjection = glm::orthoRH_ZO(-shadowOrthoSize, shadowOrthoSize,
                                               -shadowOrthoSize, shadowOrthoSize,
                                               0.1f, 30.0f);
    lightProjection[1][1] *= -1.0f;
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;

    // ===== Command buffer =====
    const VkCommandBufferBeginInfo begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    vkBeginCommandBuffer(fd.command_buffer, &begin_info);

    // ---- Shadow map pass: transition depth image for rendering ----
    VkImageMemoryBarrier shadowToDepth{};
    shadowToDepth.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    shadowToDepth.srcAccessMask = shadow_image_initialized ? VK_ACCESS_SHADER_READ_BIT : 0;
    shadowToDepth.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadowToDepth.oldLayout = shadow_image_initialized
        ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
    shadowToDepth.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowToDepth.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToDepth.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToDepth.image = shadow_image;
    // ctx.depth_format is a depth+stencil format (D24_UNORM_S8_UINT).
    // Without separateDepthStencilLayouts, barriers must cover both aspects.
    shadowToDepth.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    shadowToDepth.subresourceRange.baseMipLevel = 0;
    shadowToDepth.subresourceRange.levelCount = 1;
    shadowToDepth.subresourceRange.baseArrayLayer = 0;
    shadowToDepth.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(fd.command_buffer,
        shadow_image_initialized ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, 0,
        0, nullptr, 0, nullptr, 1, &shadowToDepth);

    VkRenderingAttachmentInfo shadowDepthAttachment{};
    shadowDepthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    shadowDepthAttachment.imageView = shadow_image_view;
    shadowDepthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowDepthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    shadowDepthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    shadowDepthAttachment.clearValue.depthStencil = {1.0f, 0};

    VkRenderingInfo shadowRenderingInfo{};
    shadowRenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    shadowRenderingInfo.renderArea = {{0, 0}, {SHADOW_MAP_SIZE, SHADOW_MAP_SIZE}};
    shadowRenderingInfo.layerCount = 1;
    shadowRenderingInfo.pDepthAttachment = &shadowDepthAttachment;
    vkCmdBeginRendering(fd.command_buffer, &shadowRenderingInfo);

    VkViewport shadowViewport{};
    shadowViewport.width = static_cast<float>(SHADOW_MAP_SIZE);
    shadowViewport.height = static_cast<float>(SHADOW_MAP_SIZE);
    shadowViewport.minDepth = 0.0f;
    shadowViewport.maxDepth = 1.0f;
    vkCmdSetViewport(fd.command_buffer, 0, 1, &shadowViewport);

    VkRect2D shadowScissor{{0, 0}, {SHADOW_MAP_SIZE, SHADOW_MAP_SIZE}};
    vkCmdSetScissor(fd.command_buffer, 0, 1, &shadowScissor);
    vkCmdSetDepthBias(fd.command_buffer, shadowDepthBias, 0.0f, 1.75f);

    VkBuffer shadowVertexBuffers[] = {vertex_buffer};
    VkDeviceSize shadowOffsets[] = {0};
    vkCmdBindVertexBuffers(fd.command_buffer, 0, 1, shadowVertexBuffers, shadowOffsets);
    vkCmdBindIndexBuffer(fd.command_buffer, index_buffer, 0, VK_INDEX_TYPE_UINT16);
    vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shadow_pipeline);
    vkCmdPushConstants(fd.command_buffer, shadow_pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(glm::mat4), &lightSpaceMatrix);

    VkDescriptorSet shadowFloorSet = descriptor_sets[std::clamp(floorTextureIndex, 0,
        static_cast<int>(descriptor_sets.size()) - 1)];
    uint32_t shadowFloorOffset = static_cast<uint32_t>(1 * dynamic_ubo_stride);
    vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        shadow_pipeline_layout, 0, 1, &shadowFloorSet, 1, &shadowFloorOffset);
    vkCmdDrawIndexed(fd.command_buffer, floor_index_count, 1, floor_index_offset,
                     static_cast<int32_t>(floor_vertex_offset), 0);

    VkDescriptorSet shadowBoxSet = descriptor_sets[std::clamp(mainTextureIndex, 0,
        static_cast<int>(descriptor_sets.size()) - 1)];
    uint32_t shadowBoxOffset = 0;
    vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        shadow_pipeline_layout, 0, 1, &shadowBoxSet, 1, &shadowBoxOffset);
    vkCmdDrawIndexed(fd.command_buffer, box_index_count, 1, 0, 0, 0);

    vkCmdEndRendering(fd.command_buffer);

    // Make the generated depth map readable by sampler2DShadow in the fragment shader.
    VkImageMemoryBarrier shadowToRead{};
    shadowToRead.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    shadowToRead.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadowToRead.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    shadowToRead.oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowToRead.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    shadowToRead.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToRead.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToRead.image = shadow_image;
    shadowToRead.subresourceRange = shadowToDepth.subresourceRange;
    vkCmdPipelineBarrier(fd.command_buffer,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0,
        0, nullptr, 0, nullptr, 1, &shadowToRead);
    shadow_image_initialized = true;

    VkClearValue clear_values[2];
    clear_values[0].color = {{0.06f, 0.06f, 0.09f, 1.0f}};
    clear_values[1].depthStencil = {1.0f, 0};

    const VkRenderPassBeginInfo rp_info = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = ctx.render_pass,
        .framebuffer = fd.framebuffer,
        .renderArea = {{0, 0}, ctx.swapchain_extent},
        .clearValueCount = 2,
        .pClearValues = clear_values,
    };

    vkCmdBeginRenderPass(fd.command_buffer, &rp_info, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width  = static_cast<float>(ctx.swapchain_extent.width);
    viewport.height = static_cast<float>(ctx.swapchain_extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(fd.command_buffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = ctx.swapchain_extent;
    vkCmdSetScissor(fd.command_buffer, 0, 1, &scissor);

    VkBuffer vertexBuffers[] = {vertex_buffer};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(fd.command_buffer, 0, 1, vertexBuffers, offsets);
    vkCmdBindIndexBuffer(fd.command_buffer, index_buffer, 0, VK_INDEX_TYPE_UINT16);

    float aspect = static_cast<float>(ctx.swapchain_extent.width) /
                   static_cast<float>(ctx.swapchain_extent.height);

    glm::vec3 front;
    front.x = cos(glm::radians(camera.yaw)) * cos(glm::radians(camera.pitch));
    front.y = sin(glm::radians(camera.pitch));
    front.z = sin(glm::radians(camera.yaw)) * cos(glm::radians(camera.pitch));
    front = glm::normalize(front);

    glm::mat4 view = glm::lookAt(camera.position, camera.position + front, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 proj = glm::perspectiveRH_ZO(glm::radians(camera.fov), aspect, 0.1f, 100.0f);
    proj[1][1] *= -1.0f;

    struct PushData {
        glm::mat4 viewProj;
        glm::mat4 lightSpaceMatrix;
    } push;
    push.viewProj = proj * view;
    push.lightSpaceMatrix = lightSpaceMatrix;

    vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

    // ---------- Draw FLOOR (slot 1, normal UV, its own texture) ----------
    vkCmdPushConstants(fd.command_buffer, pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushData), &push);

    uint32_t floorOffset = static_cast<uint32_t>(1 * dynamic_ubo_stride);
    VkDescriptorSet floorSet = descriptor_sets[std::clamp(floorTextureIndex, 0, (int)descriptor_sets.size() - 1)];
    vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipeline_layout, 0, 1, &floorSet, 1, &floorOffset);

    vkCmdDrawIndexed(fd.command_buffer, floor_index_count, 1, floor_index_offset,
                     static_cast<int32_t>(floor_vertex_offset), 0);

    // ---------- Draw MAIN BOX (slot 0, possibly triplanar, its texture) ----------
    vkCmdPushConstants(fd.command_buffer, pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushData), &push);

    uint32_t boxOffset = 0;
    VkDescriptorSet boxSet = descriptor_sets[std::clamp(mainTextureIndex, 0, (int)descriptor_sets.size() - 1)];
    vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipeline_layout, 0, 1, &boxSet, 1, &boxOffset);

    vkCmdDrawIndexed(fd.command_buffer, box_index_count, 1, 0, 0, 0);

    // ---------- Edges of the main box ----------
    if (pipeline_wire != VK_NULL_HANDLE) {
        vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_wire);
        vkCmdBindIndexBuffer(fd.command_buffer, edge_index_buffer, 0, VK_INDEX_TYPE_UINT16);
        vkCmdDrawIndexed(fd.command_buffer, static_cast<uint32_t>(edge_indices.size()), 1, 0, 0, 0);
    }

    vkCmdEndRenderPass(fd.command_buffer);
    vkEndCommandBuffer(fd.command_buffer);
}

} // namespace application
