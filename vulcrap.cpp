#include "globals.h"
#include "shader.h"
#include "matrix.h"

#include "vulkan_init.h"
#include "vulkan_util.h"

#define VK_USE_PLATFORM_LINUX_KHR    //// #define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_LINUX     //// #define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

/// fuck put teh consts!
/// fuck we are reloading the shaders somewhere down reinit_chain_and_dependencies
/// fuck look at those:
///    https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples#swapchain-image-acquire-and-present
/// fuck make it work on non-shared mem (staging buffer)
/// fuck look at the includes

static GLFWwindow* window_ = NULL;

static VkInstance       instance_;
static VkPhysicalDevice physical_device_ = nullptr;
static VkDevice         device_;
static VkSurfaceKHR     surface_;

const VkFormat        FORMAT      = VK_FORMAT_B8G8R8A8_SRGB;
const VkColorSpaceKHR COLOR_SPACE = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

static VkSwapchainKHR   chain_ = nullptr;

static VkQueue          graphics_queue_;
static VkQueue          presenting_queue_;

static VkCommandPool    cmdpool_;

const int BUFSIZE_CHAIN = 5; /// upper bound 
uint32_t n_chain_images_ = -1; /// this will be filled with actual number of swap chain imgs. -1 for 'safety'
static VkImage          chain_images_[BUFSIZE_CHAIN];
static VkImageView      chain_views_[BUFSIZE_CHAIN]; // one image view per image in chain
static VkFramebuffer    framebuffers_[BUFSIZE_CHAIN]; // one framebuffer per image view
static VkCommandBuffer  cmdbuffers_[BUFSIZE_CHAIN]; /// one cmd buffer per frame buffer in chain

/// fuck can this be static in vulkan_init
uint32_t q_family_indices_[2] = {
        /// enum {graphics, presenting};
        [graphics]   = UINT32_MAX,
        [presenting] = UINT32_MAX
};

static VkPresentModeKHR   present_mode_;

static VkExtent2D extent_;

static VkRenderPass     render_pass_;
static VkPipelineLayout pipe_layout_;
// static VkPipelineCache  pipe_cache_; // fuck need?
static VkPipeline       pipe_;

static VkDescriptorSetLayout descriptor_set_layout_; // fuck camel
static VkDescriptorPool descriptor_pool_; // fuck camel

static VkDescriptorSet descriptor_sets_[BUFSIZE_CHAIN]; /// one per swapchain, actual size is n_chain_images_

const int N_FLYING_FRAMES = 2;
static VkSemaphore image_available_[N_FLYING_FRAMES];
static VkSemaphore render_finished_[N_FLYING_FRAMES];
static VkFence frame_fence_[N_FLYING_FRAMES]; /// fence frames against being accessed by us multiple times

/// fuck? doesn't this one also also fence against above? do we really need both?
//// these don't need to be destroyed, since they take the values of frame_fence_
static VkFence chain_fence_[BUFSIZE_CHAIN]; /// fence chain images against being used as frames more than once

static int frame_ = 0; /// the frame of the N_FLYING_FRAMES we are currently operating on

/// fuck make these structs?
static VkBuffer vertex_buf_;
static VkDeviceMemory vertex_buf_mem_;

static VkBuffer vertex_idx_buf_;
static VkDeviceMemory vertex_idx_buf_mem_;

/// fuck array of above structs?
static VkBuffer uniform_bufs_[BUFSIZE_CHAIN]; // fuck why per image?
static VkDeviceMemory uniform_bufs_mem_[BUFSIZE_CHAIN]; /// fuck we should probably allocate once for all

//fuck
struct UBO {
    M4x4 M;
    M4x4 V;
    M4x4 P;
};


// fuck
struct Vertex {
    Vec3 pos;
    Vec3 col;
};

// fuck 
VkVertexInputBindingDescription bind_description {
    .binding   = 0,
    .stride    = sizeof(Vertex), // fuck is this correct? 
    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
};

// fuck
const VkVertexInputAttributeDescription attribute_description[2] = {
    {
        .location = 0,
        .binding = 0,
        .format = VK_FORMAT_R32G32B32_SFLOAT, // our vectors are 3-floats
        .offset = offsetof(Vertex, pos),
    }, 
    {
        .location = 1,
        .binding = 0,
        .format = VK_FORMAT_R32G32B32_SFLOAT,
        .offset = offsetof(Vertex, col),
    }, 
};

const Vertex vertices_[] = {
    {{-0.5, -0.5,  0.0 }, { 1.0,  0.0,  0.0 }},
    {{ 0.5, -0.5,  0.0 }, { 0.0,  1.0,  0.0 }},
    {{ 0.5,  0.5,  0.0 }, { 0.0,  0.0,  1.0 }},
    {{-0.5,  0.5,  0.0 }, { 1.0,  1.0,  1.0 }}
};

const uint16_t vertex_indices_[] = { 0, 1, 2, 2, 3, 0 };

inline int clamp(int d, int min, int max) {
  const double t = d < min ? min : d;
  return t > max ? max : t;
}

VkExtent2D clamp_extent(VkSurfaceCapabilitiesKHR cap, GLFWwindow *window)
{
    /// extent is the resolution of the swap chain images

    /// if vulkan's notion of width and height differs from what the 
    /// window manager thinks or so
    if (cap.currentExtent.width != UINT32_MAX)
        return cap.currentExtent;

    int realw, realh;
    glfwGetFramebufferSize(window, &realw, &realh);

    uint32_t w = clamp((uint32_t) realw,
                       cap.minImageExtent.width,  cap.maxImageExtent.width);
    uint32_t h = clamp((uint32_t) realh,
                       cap.minImageExtent.height, cap.maxImageExtent.height);
    return { w, h };
}

void init_swap_chain( VkPhysicalDevice physical_device,
                      VkSurfaceKHR surface,
                      GLFWwindow  *window, // fuck why is this a ptr
                      VkDevice     device,
                      VkExtent2D  *extent )
{
    dbg("init_swap_chain\n");
    VkSurfaceCapabilitiesKHR cap;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &cap);

    // fuck this seems to be one-time init code
    uint32_t min_images = cap.minImageCount + 1;
    if (cap.maxImageCount > 0 && min_images > cap.maxImageCount)
        min_images = cap.maxImageCount;

    *extent = clamp_extent(cap, window);

    VkSwapchainCreateInfoKHR create_info {
        .sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface          = surface,
        .minImageCount    = min_images,
        .imageFormat      = FORMAT,
        .imageColorSpace  = COLOR_SPACE,
        .imageExtent      = *extent,
        .imageArrayLayers = 1,
        /// we render directly to this image
        /// if we need to set up intermediate render targets use
        /// fuck VK_IMAGE_USAGE_TRANSFER_DST_BIT
        .imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .preTransform     = cap.currentTransform,
        // this is for composition with other windows
        .compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, // opaque -> ignore composition alpha
        .presentMode      = present_mode_,
        .clipped          = VK_TRUE,
        .oldSwapchain     = VK_NULL_HANDLE,
    };

    if (q_family_indices_[graphics] != q_family_indices_[presenting]) {
        /// if graphics and presenting q differ we use the VK_SHARING_MODE_CONCURRENT
        /// since in VK_SHARING_MODE_EXCLUSIVE we have to do more work
        /// fuck: consider using VK_SHARING_MODE_EXCLUSIVE for better performance
        create_info.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        create_info.queueFamilyIndexCount = arrlen(q_family_indices_);
        create_info.pQueueFamilyIndices   = q_family_indices_;
    }
    else {
        create_info.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE;
        create_info.queueFamilyIndexCount = 0; // Optional
        create_info.pQueueFamilyIndices   = nullptr; // Optional
    }

    exit_if( vkCreateSwapchainKHR(device, &create_info, nullptr, &chain_) );

    vkGetSwapchainImagesKHR(device, chain_, &n_chain_images_, nullptr);

    dbg(" requested %u images. got %u\n", min_images, n_chain_images_);

    exit_if(n_chain_images_ > BUFSIZE_CHAIN);

    vkGetSwapchainImagesKHR(device, chain_, &n_chain_images_, chain_images_);
}

void init_image_views( VkDevice dev,
                       uint32_t n_images,
                       VkImage *chain_images,
                       VkImageView *chain_views )
{
    /// fuck n_chain_images_ arg
    for(int i=0; i < n_images; ++i) {
        VkImageViewCreateInfo create_info {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = chain_images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = FORMAT,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel   = 0,
                .levelCount     = 1,
                .baseArrayLayer = 0,
                .layerCount     = 1,
            },
        };

        exit_if( vkCreateImageView(dev, &create_info, nullptr, &chain_views[i]) );
    }
}

/// fuck we wrap just for not having to include glfw in main. 
/// perhaps this is shit
void poll_input()  { glfwPollEvents(); }
bool should_quit() { return glfwWindowShouldClose(window_); }

void on_glfw_error(int error, const char* description) {
    nfo("GLFW error: %s\n", description);
}

// fuck perhaps not here?
void init_glfw_window() {
    dbg("init_glfw_window()\n");
    if (!glfwInit())
        err_exit("Cannot initialize GLFW.");
    if (!glfwVulkanSupported())
        err_exit("GLFW failed to find the Vulkan loader.");

    glfwSetErrorCallback(on_glfw_error);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE); /// forbid resizing, see below
    /// fuck: this is not implemented since we are notified by vulkan through 
    ///    vkAcquireNextImageKHR() == VK_ERROR_OUT_OF_DATE_KHR
    /// or vkQueuePresentKHR();    == VK_ERROR_OUT_OF_DATE_KHR
    /// return codes. we should implement this also since above is not guaranteed
    //     glfwSetFramebufferSizeCallback(window_, resize_window);

    window_ = glfwCreateWindow(800, 600, "Vulkan", nullptr, nullptr);
}

void init_renderpass(VkDevice dev) {
    dbg("init_renderpass\n");

    // fuck all of this is constant
    VkAttachmentDescription colorAttachment {
        .format         = FORMAT,
        .samples        = VK_SAMPLE_COUNT_1_BIT,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
    };

    VkAttachmentReference colorAttachmentRef{
        .attachment    = 0,
        .layout        = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    };

    VkSubpassDescription subpass{
        .pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,     ///  ->  shader
        .pColorAttachments    = &colorAttachmentRef,
    };

    /// fuck the subpass dependency is probably not needed. 
    /// see https://www.reddit.com/r/vulkan/comments/701qqz/vk_subpass_external_presentation_question/
    VkSubpassDependency dependency {
        .srcSubpass    = VK_SUBPASS_EXTERNAL,
        .dstSubpass    = 0,
        .srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .srcAccessMask = 0,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
    };

    VkRenderPassCreateInfo pass_info{
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments    = &colorAttachment,
        .subpassCount    = 1,
        .pSubpasses      = &subpass,
        .dependencyCount = 1,
        .pDependencies   = &dependency,
    };

    exit_if( vkCreateRenderPass(dev, &pass_info, nullptr, &render_pass_) );
}

/// fuck split
/// fuck globals
void init_pipeline( VkDevice dev,
                    VkDescriptorSetLayout descriptor_set_layout,
                    VkExtent2D extent )
{
    VkShaderModule vert = load_shader(dev, "vert.spv");
    VkShaderModule frag = load_shader(dev, "frag.spv");

    VkPipelineShaderStageCreateInfo vert_info {
        .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage  = VK_SHADER_STAGE_VERTEX_BIT,
        .module = vert,
        .pName  = "main",
        .pSpecializationInfo = nullptr, // shader constants
    };

    VkPipelineShaderStageCreateInfo frag_info {
        .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = frag,
        .pName  = "main",
    };

    VkPipelineShaderStageCreateInfo shader_stages[2] = {vert_info, frag_info};

    VkPipelineVertexInputStateCreateInfo vert_input_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount   = 1,
        .pVertexBindingDescriptions      = &bind_description,
        .vertexAttributeDescriptionCount = 2,
        .pVertexAttributeDescriptions    = attribute_description,
    };

    VkPipelineInputAssemblyStateCreateInfo assembly_info{
        .sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE,
    };

    VkViewport viewport{
        .x = 0.0f,
        .y = 0.0f,
        .width  = (float) extent.width,
        .height = (float) extent.height,
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    VkRect2D scissor{
        .offset = {0, 0},
        .extent = extent,
    };

    VkPipelineViewportStateCreateInfo viewport_info {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .pViewports    = &viewport,
        .scissorCount  = 1,
        .pScissors     = &scissor,
    };

    VkPipelineRasterizationStateCreateInfo raster_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable         = VK_FALSE,
        .rasterizerDiscardEnable  = VK_FALSE,
        .polygonMode              = VK_POLYGON_MODE_FILL, //  here
        .cullMode                 = VK_CULL_MODE_BACK_BIT,
        .frontFace                = VK_FRONT_FACE_CLOCKWISE,
        .depthBiasEnable          = VK_FALSE,
        .depthBiasConstantFactor  = 0.0f, //  Optional
        .depthBiasClamp           = 0.0f, //  Optional
        .depthBiasSlopeFactor     = 0.0f, //  Optional
        .lineWidth                = 1.0f,
    };

    /// fuck doit
    VkPipelineMultisampleStateCreateInfo multisample_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples  = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable   = VK_FALSE,
        .minSampleShading      = 1.0f, // Optional
        .pSampleMask           = nullptr, // Optional
        .alphaToCoverageEnable = VK_FALSE, // Optional
        .alphaToOneEnable      = VK_FALSE, // Optional
    };
    
    VkPipelineColorBlendAttachmentState blend_attachment_info {
        .blendEnable    = VK_FALSE,
        .colorWriteMask =   VK_COLOR_COMPONENT_R_BIT  
                          | VK_COLOR_COMPONENT_G_BIT 
                          | VK_COLOR_COMPONENT_B_BIT 
                          | VK_COLOR_COMPONENT_A_BIT,
    };
    VkPipelineColorBlendAttachmentState att_states[1] = {blend_attachment_info};

    VkPipelineColorBlendStateCreateInfo blend_info {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = att_states,
    };

    /// fuck do we need this?
    //     VkDynamicState dynamic_state[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_LINE_WIDTH };
    //     VkPipelineDynamicStateCreateInfo dynamic_state_info {
    //         .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
    //         .dynamicStateCount = 2,
    //         .pDynamicStates    = dynamic_state,
    //     };

    VkPipelineLayoutCreateInfo layout_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,       //  Optional
        .pSetLayouts            = &descriptor_set_layout, /// fuck global! let this be created inside of this function?
        .pushConstantRangeCount = 0,       //  Optional
        .pPushConstantRanges    = nullptr, //  Optional
    };

    exit_if( vkCreatePipelineLayout(dev, &layout_info, nullptr, &pipe_layout_) );

    VkGraphicsPipelineCreateInfo pipe_info {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount          = arrlen(shader_stages),
        .pStages             = shader_stages,
        .pVertexInputState   = &vert_input_info,
        .pInputAssemblyState = &assembly_info,
        .pViewportState      = &viewport_info,
        .pRasterizationState = &raster_info,
        .pMultisampleState   = &multisample_info,
        .pDepthStencilState  = nullptr,
        .pColorBlendState    = &blend_info,
        // .pDynamicState       = &dynamic_state_info,
        .pDynamicState       = nullptr,
        .layout              = pipe_layout_,
        .renderPass          = render_pass_,
        .subpass             = 0,
        .basePipelineHandle  = VK_NULL_HANDLE, //  Optional
        .basePipelineIndex   = -1,             //  Optional
    };

    /// fuck need?
    //     VkPipelineCacheCreateInfo cache_info = 
    //         {.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    //     exit_if( vkCreatePipelineCache(dev, &cache_info, NULL, &pipe_cache_) );

    //fuck test exitif

    VkPipelineCache  pipe_cache_ = VK_NULL_HANDLE; // fuck need?

    exit_if(
        vkCreateGraphicsPipelines(dev, pipe_cache_, 1, &pipe_info, NULL, &pipe_) );

    vkDestroyShaderModule(dev, frag, nullptr);
    vkDestroyShaderModule(dev, vert, nullptr);
}

void init_frambuffers( VkDevice     dev,         
                       VkImageView  chain_views[], uint32_t   n_views,
                       VkRenderPass render_pass,   VkExtent2D extent )
{
    for (size_t i = 0; i < n_views; ++i) {
        VkImageView attachments[] = { chain_views[i] };

        VkFramebufferCreateInfo fb_info{
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                .renderPass      = render_pass,
                .attachmentCount = 1,
                .pAttachments    = attachments,
                .width           = extent.width,
                .height          = extent.height,
                .layers          = 1,
        };

        exit_if(
            vkCreateFramebuffer(dev, &fb_info, nullptr, &framebuffers_[i]) );
    };
}

/// fuck perhaps separate pool and buffers
void init_cmdpool_and_buffers( VkDevice dev, 
                               uint32_t n_chain_images,
                               VkCommandPool   *cmdpool,
                               VkCommandBuffer *cmdbuffers )
{
    dbg("init_cmdpool_and_buffers\n");
    VkCommandPoolCreateInfo pool_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = 0, /// hier Optional 
        .queueFamilyIndex = q_family_indices_[graphics],
    };
    exit_if ( vkCreateCommandPool(dev, &pool_info, nullptr, cmdpool) );

    VkCommandBufferAllocateInfo alloc_info {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool        = *cmdpool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = n_chain_images,
    };
    exit_if( vkAllocateCommandBuffers(dev, &alloc_info, cmdbuffers) );
}

/// fuck when exactly does that need to happen? is it one time init code?
/// if so move to init_cmdpool_and_buffers
void record_cmdbuffers(
                        uint32_t n_buffers, // one cmdbuffer per framebuffer
                        const VkFramebuffer   framebuffers[],
                        const VkDescriptorSet descriptor_sets[],
                        VkBuffer          vertex_buf,
                        /// fuck we need the len of the indices
                        VkBuffer          vertex_idx_buf,
                        VkRenderPass      render_pass,
                        VkExtent2D        extent,
                        VkPipeline        pipe,
                        VkPipelineLayout  pipe_layout,
                        VkCommandBuffer  *cmdbuffers
                        )
{
    dbg("record_cmdbuffers()\n");
    for (size_t i = 0; i < n_buffers; i++) {
        VkCommandBufferBeginInfo begin_info{};
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        exit_if( vkBeginCommandBuffer(cmdbuffers[i], &begin_info) );

        VkClearValue clearColor = {{{0.0f, 0.0f, 0.0f, 1.0f}}};

        VkRenderPassBeginInfo pass_begin_info {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass      = render_pass,
            .framebuffer     = framebuffers[i],
            .renderArea      = { {0, 0}, extent },
            .clearValueCount = 1,
            .pClearValues    = &clearColor,
        };

        vkCmdBeginRenderPass(cmdbuffers[i], &pass_begin_info, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmdbuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);

        VkBuffer bufs[] = {vertex_buf};
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(cmdbuffers[i], 0, 1, bufs, offsets);

        vkCmdBindIndexBuffer(cmdbuffers[i], vertex_idx_buf, 0, VK_INDEX_TYPE_UINT16);

        vkCmdBindDescriptorSets(cmdbuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS,
                                pipe_layout, 0, 1, &descriptor_sets[i], 0, nullptr);

//         vkCmdDraw(cmdbuffers[i], 3, 1, 0, 0);
//
//         /////  fuck the length here will be part of some struct
//         // fuck global
        vkCmdDrawIndexed(cmdbuffers[i], arrlen(vertex_indices_), 1, 0, 0, 0);

        vkCmdEndRenderPass(cmdbuffers[i]);

        exit_if( vkEndCommandBuffer(cmdbuffers[i]) );
    }
}


void init_semaphores(VkDevice dev) {
    VkSemaphoreCreateInfo sinfo { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };

    VkFenceCreateInfo finfo {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };

    for (int i=0; i<N_FLYING_FRAMES; i++) {
        exit_if(vkCreateSemaphore(dev, &sinfo, nullptr, &image_available_[i]));
        exit_if(vkCreateSemaphore(dev, &sinfo, nullptr, &render_finished_[i]));

        exit_if(vkCreateFence(dev, &finfo, nullptr, &frame_fence_[i]));
    }

    for (int i=0; i < n_chain_images_; ++i)
        chain_fence_[i] = VK_NULL_HANDLE;
}

/// fuck camel std globals
void init_uniform_buffers( uint32_t n_buf,
                           VkBuffer uniform_buf[],
                           VkDeviceMemory uniform_buf_mem[] )
{
    VkDeviceSize size = sizeof(UBO); /// fuck UBO global and this is probably wrong

    //// fuck we probably should allocate all the memory in one call, no?
    for (; n_buf > 0; --n_buf) {
        make_buf( physical_device_, device_,  /// fuck globals
                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  size, uniform_buf++, uniform_buf_mem++ );
    }
}

/// fuck camel globals  perhaps integrate in calling function
void init_descriptor_pool( VkDevice dev, uint32_t n_descriptors,
                           VkDescriptorPool *pool )
{
    _assert(n_descriptors != -1);

    VkDescriptorPoolSize pool_size{
        .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = n_descriptors,
    };

    VkDescriptorPoolCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = n_descriptors,
        .poolSizeCount = 1,
        .pPoolSizes    = &pool_size,
    };

    exit_if( vkCreateDescriptorPool(dev, &info, nullptr, pool) );
}

/// fuck globals inputs
void init_descriptor_sets(
                            VkDevice dev,
                            VkDescriptorPool descriptor_pool,
                            VkDescriptorSetLayout descriptor_set_layout,
                            const VkBuffer uniform_bufs[],
                            uint32_t n_layouts,
                            VkDescriptorSet descriptor_sets[]
        )

{
    _assert(n_layouts != -1);

    VkDescriptorSetLayout layouts[n_layouts];
    for (int i=0; i < n_layouts; ++i)
        layouts[i] = descriptor_set_layout;


    VkDescriptorSetAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = descriptor_pool,
        .descriptorSetCount = n_layouts,
        .pSetLayouts        = layouts,
    };

    exit_if( vkAllocateDescriptorSets(dev, &allocInfo, descriptor_sets) );

    for (int i=0; i < n_layouts; ++i) {
        VkDescriptorBufferInfo buffer_info{
            .buffer = uniform_bufs[i],
            .offset = 0,
            .range  = sizeof(UBO),        ///  fuck  is  that  really  right
        };
        dbg("fuck %lu sizeof(UBO) ", sizeof(UBO)); 

        VkWriteDescriptorSet write_set{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet           = descriptor_sets[i],
                .dstBinding       = 0,
                .dstArrayElement  = 0,
                .descriptorCount  = 1,
                .descriptorType   = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .pBufferInfo      = &buffer_info,
        };

//         pDescriptorWrites[0].pBufferInfo[0].buffer

        vkUpdateDescriptorSets(dev, 1, &write_set, 0, nullptr);
    }
}

void clean_swapchain() {
    vkDeviceWaitIdle(device_);

    for (int i=0; i < n_chain_images_; i++)
        vkDestroyFramebuffer(device_, framebuffers_[i], nullptr);

    vkFreeCommandBuffers(device_, cmdpool_, n_chain_images_, cmdbuffers_);
    vkDestroyCommandPool(device_, cmdpool_, nullptr);

    vkDestroyPipeline(device_, pipe_, nullptr);
    vkDestroyPipelineLayout(device_, pipe_layout_, nullptr);

    for (int i=0; i < n_chain_images_; i++)
        vkDestroyImageView(device_, chain_views_[i], nullptr);

    vkDestroySwapchainKHR(device_, chain_, nullptr);
}

void cleanup() {
    vkDeviceWaitIdle(device_);

    for (size_t i = 0; i < N_FLYING_FRAMES; ++i) {
        vkDestroySemaphore(device_, render_finished_[i], nullptr);
        vkDestroySemaphore(device_, image_available_[i], nullptr);
        vkDestroyFence(device_, frame_fence_[i], nullptr);
    }

    clean_swapchain();

    vkDestroyDescriptorSetLayout(device_, descriptor_set_layout_, nullptr);

    vkDestroyBuffer(device_, vertex_buf_, nullptr);
    vkFreeMemory(device_, vertex_buf_mem_, nullptr);

    vkDestroyBuffer(device_, vertex_idx_buf_, nullptr);
    vkFreeMemory(device_, vertex_idx_buf_mem_, nullptr);

    for (size_t i = 0; i < n_chain_images_; ++i) {
        vkDestroyBuffer(device_, uniform_bufs_[i], nullptr);
        vkFreeMemory(device_, uniform_bufs_mem_[i], nullptr);
    }
    vkDestroyDescriptorPool(device_, descriptor_pool_, nullptr);

    vkDestroyRenderPass(device_, render_pass_, nullptr);

    nfo("graphics cleanup\n");
    // fuck where does that go?
    //     vkDestroyPipelineCache(__device, pipe_cache_, NULL);

    vkDestroySurfaceKHR(instance_, surface_, nullptr);
    vkDestroyDevice(device_, nullptr);
    vkDestroyInstance(instance_, nullptr);
    glfwDestroyWindow(window_);
    glfwTerminate();
}

/// creates swap chain images, views and everything that depends 
/// transitively on window extent. needs to be called again on 
/// resize events.
//
/// fuck make dependencies explicit
/// fuck make return values explicit!
void reinit_chain_and_dependencies() {
    bool first_run = chain_ == nullptr;
    dbg("reinit_chain_and_dependencies()\n first_run %d", first_run);

    if (!first_run) clean_swapchain();

    init_swap_chain(physical_device_, surface_, window_, device_, &extent_);

    init_image_views(device_, n_chain_images_, chain_images_, chain_views_);

    /// fuck: Viewport and scissor rectangle size is specified during graphics
    /// pipeline creation, so the pipeline also needs to be rebuilt. 
    /// !! fuck It is possible to avoid recreating this by using dynamic state 
    /// for the viewports and scissor rectangles.
    init_pipeline(device_, descriptor_set_layout_, extent_);

    init_frambuffers(device_, chain_views_, n_chain_images_, render_pass_, extent_);

    /// fuck that does not have to be recreated on resize. it's easier to just do it.
    //// move it down
    init_cmdpool_and_buffers(device_, n_chain_images_, &cmdpool_, cmdbuffers_);

    if (first_run) {
        init_descriptor_pool(device_, n_chain_images_, &descriptor_pool_);

        init_uniform_buffers(n_chain_images_, uniform_bufs_, uniform_bufs_mem_);

        init_descriptor_sets(device_,       descriptor_pool_, descriptor_set_layout_,
                             uniform_bufs_, n_chain_images_,  descriptor_sets_);
    }

    record_cmdbuffers(
            n_chain_images_, 
            framebuffers_,
            descriptor_sets_,
            vertex_buf_,
            vertex_idx_buf_,
            render_pass_,
            extent_,
            pipe_,
            pipe_layout_,
            cmdbuffers_
            );
}

void init_descriptor_set_layout( VkDescriptorSetLayout *descriptor_set_layout ) {
    VkDescriptorSetLayoutBinding layout_binding{
        .binding = 0,
        .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
    };

    VkDescriptorSetLayoutCreateInfo layout_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings    = &layout_binding,
    };

    exit_if( vkCreateDescriptorSetLayout(device_, &layout_info, nullptr, descriptor_set_layout) );
}


/// fuck uses globals 
#include <string.h> // memcopy
void init_vertex_buffer(VkPhysicalDevice pdev, VkDevice dev) {
    uint32_t size = sizeof(vertices_);
    VkMemoryPropertyFlags props =   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 
                                  & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
                                  & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    make_buf(pdev, dev, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, props,
             size,  &vertex_buf_, &vertex_buf_mem_);

    /// fuck what about shared memory
    void *data;
    vkMapMemory(dev, vertex_buf_mem_, 0, size, 0, &data);
    memcpy(data, vertices_, size);
    vkUnmapMemory(dev, vertex_buf_mem_);
}

void init_vertex_index_buffer() {
    VkDeviceSize size = sizeof(vertex_indices_);

    VkBufferUsageFlags usage =   VK_BUFFER_USAGE_TRANSFER_DST_BIT
                               | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;

    VkMemoryPropertyFlags props = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    make_buf(physical_device_, device_, usage, props,
             size, &vertex_idx_buf_, &vertex_idx_buf_mem_);

    void *data;
    vkMapMemory(device_, vertex_idx_buf_mem_, 0, size, 0, &data);
    memcpy(data, vertex_indices_, size);
    vkUnmapMemory(device_, vertex_idx_buf_mem_);
}

void init_graphics(bool enable_validation) {
    dbg("init_graphics\n");

    init_glfw_window(); /// fuck does this have to come first?

    uint32_t n_ext = 0;
    const char** exts;
    exts = glfwGetRequiredInstanceExtensions(&n_ext);
    if (!exts)
        err_exit("glfwGetRequiredInstanceExtensions failed");

    init_instance(enable_validation, n_ext, exts, &instance_);

    /// fuck do it 
    //  https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Physical_devices_and_queue_families
    //    search setupDebugMessenger()
    //
    //     set_up_debug_logging();

    dbg("glfwCreateWindowSurface\n");
    if (glfwCreateWindowSurface(instance_, window_, NULL, &surface_) != VK_SUCCESS)
        err_exit("glfwCreateWindowSurface(instance_, window_, NULL, &surface_) != VK_SUCCESS");

    select_physical_device(surface_, instance_,
                           q_family_indices_, &present_mode_, &physical_device_);

    /// a logical device is a collection of activated features from a physical device:
    ///  i.e. queue_families, device extensions
    init_logical_device_and_queues( physical_device_, q_family_indices_,
                                    &graphics_queue_, &presenting_queue_, &device_ );

    init_renderpass(device_);

    // fuck args and return vals
    init_vertex_buffer(physical_device_, device_);
    // fuck args and return vals
    init_vertex_index_buffer();

    // fuck args and return vals
    // fuck camel
    init_descriptor_set_layout(&descriptor_set_layout_);

    // fuck args and return vals
    reinit_chain_and_dependencies();


    init_semaphores(device_);
}

/// fuck camel globals what not
/// fuck this all is wasteful
void updateUniformBuffer(uint32_t currentImage) {
    double t = glfwGetTime();
    UBO ubo;
//     ubo.model = glm::rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
//     ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
//     ubo.proj = glm::perspective(glm::radians(45.0f), swapChainExtent.width / (float) swapChainExtent.height, 0.1f, 10.0f);

    ubo.M[0][0] += 0.01*t;
    /// ubo.proj[1][1] *= -1;// glm -> opengl y-flipped
    void* data;
    ///// fuck check memory layout!
    vkMapMemory(device_, uniform_bufs_mem_[currentImage], 0, sizeof(ubo), 0, &data);
    memcpy(data, &ubo, sizeof(ubo));
    vkUnmapMemory(device_, uniform_bufs_mem_[currentImage]);
}

void draw() {
//     dbg("draw()\n");
    vkWaitForFences(device_, 1, &frame_fence_[frame_], VK_TRUE, UINT64_MAX);

    uint32_t idx; VkResult res;
    res = vkAcquireNextImageKHR(device_, chain_, UINT64_MAX, 
                                image_available_[frame_], VK_NULL_HANDLE,
                                &idx);

    if (res == VK_ERROR_OUT_OF_DATE_KHR) {
        dbg("out of draw() at vkAcquireNextImageKHR\n");
        reinit_chain_and_dependencies();
        return;
    }
    else 
        exit_if(res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR);

    /// fuck doesn't this imply the other fences?
    if (chain_fence_[idx] != VK_NULL_HANDLE)
        vkWaitForFences(device_, 1, &chain_fence_[idx], VK_TRUE, UINT64_MAX);

    // Mark the image as now being in use by this frame
    chain_fence_[idx] = frame_fence_[frame_]; /// fuck isn't this trivially 'signaled' at this point?

    updateUniformBuffer(idx);
    
    /// we want to wait before writing to the color attachment
    /// fuck, if we only use one, why have an array
    VkSemaphore wait_semaphores[]   = { image_available_[frame_] };
    VkPipelineStageFlags wait_mask[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

    /// fuck, if we only use one, why have an array
    VkSemaphore signal_semaphores[1] = { render_finished_[frame_] };

    VkSubmitInfo submit_info {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount   = arrlen(wait_semaphores), // NOLINT (clang false warning)
        .pWaitSemaphores      = wait_semaphores,
        .pWaitDstStageMask    = wait_mask,
        .commandBufferCount   = 1,
        .pCommandBuffers      = &cmdbuffers_[idx],
        .signalSemaphoreCount = arrlen(signal_semaphores), // NOLINT (clang false warning)
        .pSignalSemaphores    = signal_semaphores,
    };

    vkResetFences(device_, 1, &frame_fence_[frame_]);

    /// fuck skip the exit_if hier
    exit_if( vkQueueSubmit(graphics_queue_, 1, &submit_info, frame_fence_[frame_]) );

    VkSwapchainKHR chains[1] = {chain_};
    VkPresentInfoKHR present_info {
        .sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = arrlen(signal_semaphores), // NOLINT
        .pWaitSemaphores    = signal_semaphores,
        .swapchainCount     = arrlen(signal_semaphores), // NOLINT
        .pSwapchains        = chains,
        .pImageIndices      = &idx,
        .pResults           = nullptr, //  Optional
    };

    res = vkQueuePresentKHR(presenting_queue_, &present_info);

    if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR) {
        dbg("out of draw() at vkQueuePresentKHR\n");
        reinit_chain_and_dependencies();
    }
    else if (res != VK_SUCCESS)
        err_exit("vkQueuePresentKHR() != VK_SUCCESS");

    frame_ = (frame_ + 2) % N_FLYING_FRAMES;
}
