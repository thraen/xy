#include "globals.h"

#include "matrix.h"
#include "shader.h"
#include "load_gltf.h"

#include "vulkan_init.h"
#include "vulkan_util.h"

#include "input.h"

#define VK_USE_PLATFORM_LINUX_KHR    //// #define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_LINUX     //// #define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <string.h> // memcopy

/// fuck fuckfuck FUCK
// #define GLM_FORCE_RADIANS
// #define GLM_FORCE_DEPTH_ZERO_TO_ONE
// #include <glm/glm.hpp>
// #include <glm/gtc/matrix_transform.hpp>
// struct UniformBufferObject {   
//     alignas(16) glm::mat4 model;
//     alignas(16) glm::mat4 view;
//     alignas(16) glm::mat4 proj;
// };


////
//// Conventions:  fuck fill this. 
////  axes up/down lr ...
////  clip space (z: 0-1?) (-> viewport, maxDepth, minDepth)
////  angles clockwise/counterclockwise
////  face culling/orientation
//// fuck turn on face culling! again and sort that shit out
////  matrix memory layout, alignment, multiplication

/// fuck put teh consts!
/// fuck we are reloading the shaders somewhere down reinit_chain_and_dependencies
/// fuck look at those:
///    https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples#swapchain-image-acquire-and-present
/// fuck make it work on non-shared mem (staging buffer)
/// fuck look at the includes
/// fuck if you write init_ in front of everything you could as well leave it away
/// You need to stop:
/// * Allocating and freeing the space for your staging buffer on every upload. Create enough staging memory and buffer space at the start of your application and just keep it around.
/// * Unmapping the memory; there's pretty much no point to that in Vulkan unless you're about to delete said memory. Which again is not something you ought to be doing.
/// * Submitting a transfer operation the moment you finish building it. I don't see your CB/queue work, so I imagine that transitionImageLayout and copyBufferToImage are not merely building CB information but also submitting it. That's killing performance (especially if transitionImageLayout also submits work). You want to have as few submits per-frame as possible, ideally only one per queue that you actually use.

static GLFWwindow* window_ = NULL;

static VkInstance instance_;

static VkDebugUtilsMessengerEXT debug_messenger_;

static VkPhysicalDevice physical_device_ = nullptr;
static VkDevice         device_;
static VkSurfaceKHR     surface_;

const VkFormat        IMG_FORMAT  = VK_FORMAT_B8G8R8A8_SRGB;
const VkColorSpaceKHR COLOR_SPACE = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

const VkMemoryPropertyFlags SHARED_MEM_PROPS =   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 
                                        // fuck i think this should be (host visble OR! host cohorent) AND local
                                               & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
                                               & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

// const VkFormat DEPTH_IMG_FORMAT  = VK_FORMAT_D32_SFLOAT_S8_UINT; /// fuck this should be queried?
const VkFormat DEPTH_IMG_FORMAT  = VK_FORMAT_D32_SFLOAT; /// fuck this should be queried?

static VkSwapchainKHR   chain_ = nullptr;

static VkQueue          graphics_queue_;
static VkQueue          presenting_queue_;

static VkCommandPool    cmdpool_;

/// upper bound for number of swap chain images
const int BUFSIZE_CHAIN = 5;
/// actual number of swap chain imgs. determined at run time. init with -1 for 'safety'
uint32_t n_chain_images_ = -1;

static VkImage          chain_images_[BUFSIZE_CHAIN];
static VkImageView      chain_views_[BUFSIZE_CHAIN]; // one image view per image in chain
static VkFramebuffer    framebuffers_[BUFSIZE_CHAIN]; // one framebuffer per image view
static VkCommandBuffer  cmdbuffers_[BUFSIZE_CHAIN]; /// one cmd buffer per frame buffer in chain

static uint32_t q_family_indices_[2] = {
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

static VkDescriptorSetLayout descriptor_set_layout_;
static VkDescriptorPool descriptor_pool_;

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
static VkDeviceMemory vertex_buf_mem_; ////fuck make one big memory block large enough

static VkBuffer colour_buf_;
static VkDeviceMemory colour_buf_mem_;

static VkBuffer uv_buf_;
static VkDeviceMemory uv_buf_mem_;

static VkBuffer vertex_idx_buf_;
static VkDeviceMemory vertex_idx_buf_mem_;

/// fuck array of above structs?
static VkBuffer uniform_bufs_[BUFSIZE_CHAIN]; // fuck why per image?
static VkDeviceMemory uniform_bufs_mem_[BUFSIZE_CHAIN]; /// fuck we should probably allocate once for all

static VkImage texture_image_;
static VkDeviceMemory texture_image_mem_;
static VkImageView texture_image_view_;
static VkSampler texture_sampler_;

/// fuck camel
static VkImage depthImage;
static VkDeviceMemory depthImageMemory;
static VkImageView depthImageView;

//fuck
struct UBO {
    mat4 M;
    mat4 V;
    mat4 P;
};

// fuck
struct Vertex {
    vec3 pos; // fuck should the attributes be interleaved like this? I think not
    vec3 col;
    vec2 uv;
};

enum BindingN { VERTEX_BINDING = 0, COLOUR_BINDING = 1, UV_BINDING = 2 };

// fuck move
const VkVertexInputBindingDescription vertex_bind_description {
    .binding   = VERTEX_BINDING,
    .stride    = sizeof(vec3),
    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
};

const VkVertexInputBindingDescription colour_bind_description {
    .binding   = COLOUR_BINDING,
    .stride    = sizeof(vec3),
    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
};

const VkVertexInputBindingDescription uv_bind_description {
    .binding   = UV_BINDING,
    .stride    = sizeof(vec2),
    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
};

// fuck
const VkVertexInputAttributeDescription attribute_description[3] = {
    {
        .location = 0,
        .binding = VERTEX_BINDING,
        .format = VK_FORMAT_R32G32B32_SFLOAT, // our vectors are 3-floats
        .offset = 0,
    }, 
    {
        .location = 1,
        .binding = COLOUR_BINDING,
        .format = VK_FORMAT_R32G32B32_SFLOAT,
        .offset = 0,
    }, 
    {
        .location = 2,
        .binding = UV_BINDING,
        .format = VK_FORMAT_R32G32_SFLOAT,
        .offset = 0,
    }, 
};

vec3 vertex_colours__[] = {
    { 1.0,  0.0,  0.0 }, 
    { 1.0,  0.0,  0.0 }, 
    { 1.0,  0.0,  0.0 }, 
    { 1.0,  0.0,  0.0 }, 

    { 0.0,  1.0,  0.0 }, 
    { 0.0,  1.0,  0.0 }, 
    { 0.0,  1.0,  0.0 }, 
    { 0.0,  1.0,  0.0 }, 

    { 0.0,  0.0,  1.0 }, 
    { 0.0,  0.0,  1.0 }, 
    { 0.0,  0.0,  1.0 }, 
    { 0.0,  0.0,  1.0 }, 
};

vec2 vertex_uvs__[] = {
     {1.0, 0.0} ,
     {0.0, 0.0} ,
     {0.0, 1.0} ,
     {1.0, 1.0} ,

     {1.0, 0.0} ,
     {0.0, 0.0} ,
     {0.0, 1.0} ,
     {1.0, 1.0} ,

     {1.0, 0.0} ,
     {0.0, 0.0} ,
     {0.0, 1.0} ,
     {1.0, 1.0} ,
};

const float zn__ = -0.1 + 0.0;
const float z0__ =  0.0 + 0.0;
const float zf__ =  0.1 + 0.0;

vec3 vertices__[] = {
    {-0.2 -0.3, -0.1, zn__ },
    { 0.2 -0.3, -0.1, zn__ },
    { 0.2 -0.3,  0.1, zn__ },
    {-0.2 -0.3,  0.1, zn__ },

    {-0.2 +0.0, -0.2, z0__ },
    { 0.2 +0.0, -0.2, z0__ },
    { 0.2 +0.0,  0.0, z0__ },
    {-0.2 +0.0,  0.0, z0__ },

    {-0.2 +0.3, -0.1, zf__ },
    { 0.2 +0.3, -0.1, zf__ },
    { 0.2 +0.3,  0.1, zf__ },
    {-0.2 +0.3,  0.1, zf__ },
};

uint16_t vertex_indices__[] = {
    0, 1, 2, 2, 3, 0,
    4, 5, 6, 6, 7, 4,
    8, 9,10,10,11, 8,
};

int n_vertices_;
vec3 *vertices_; // fuck struct
vec3 *vertex_colours_; // fuck struct
vec2 *uvs_; // fuck struct
int n_vertex_idxs_; uint16_t *vertex_indices_;

void fuck_model( int *nv,  vec3 **vertices,
                           vec3 **colours,
                           vec2 **uvs,
                 int *nvi, uint16_t **vertex_indices )
{
    *nv=arrlen(vertices__);
    *vertices = vertices__;
    *nvi = arrlen(vertex_indices__);
    *vertex_indices = vertex_indices__;

    *colours = vertex_colours__;
    *uvs = vertex_uvs__;


    /*
    char *_vertices; char *_vertex_indices; char *_colours; char *_uvs;

    char *dat;
    load_model("models/iko.glb",
//     load_model("models/BoxTextured.glb",
//     load_model("models/cube.glb",
//     load_model("models/square.glb",
                nv,  &_vertices, &_colours, &_uvs,
                nvi, &_vertex_indices,
                &dat );
    *vertices = (vec3  *)  _vertices;
//     *colours  = (vec3  *)  _colours;
    *uvs      = (vec2  *)  _uvs;
    *vertex_indices = (uint16_t *) _vertex_indices;
//     brk
    */
}



/// fuck globals camel
/// fuck move to util
void createImage(uint32_t w, uint32_t h, VkFormat fmt, VkImageTiling tiling,
                 VkImageUsageFlags  usage, VkMemoryPropertyFlags  props,
                 VkImage           *image, VkDeviceMemory        *imageMemory)
{
    VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = fmt,
        .extent        = { .width = w, .height = h, .depth = 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = tiling,
        .usage         = usage,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        //         .initialLayout = VK_IMAGE_LAYOUT_PREINITIALIZED, // fuck acutally we'd need this when we write directly to the image?. but it works anyways
    };
    exit_if( vkCreateImage(device_, &imageInfo, nullptr, image) );

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(device_, *image, &requirements);
    dbg(" image requirements: size %lu, align %lu \n", requirements.size, requirements.alignment);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = requirements.size;
    allocInfo.memoryTypeIndex = find_memtype(physical_device_, requirements.memoryTypeBits, props);

    exit_if( vkAllocateMemory(device_, &allocInfo, nullptr, imageMemory) );

    vkBindImageMemory(device_, *image, *imageMemory, 0);
}

/// fuck should we keep that? it does not do much
/// fuck move to helper?
void make_2d_img_view( VkDevice dev,
                       VkImage img, VkFormat fmt, VkImageAspectFlags aspect_mask,
                       VkImageView *ret )
{
    VkImageViewCreateInfo info {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = img,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format   = fmt,
        .subresourceRange = {
            .aspectMask       = aspect_mask,
            .baseMipLevel     = 0,
            .levelCount       = 1,
            .baseArrayLayer   = 0,
            .layerCount       = 1,
        },
    };
    exit_if( vkCreateImageView(dev, &info, nullptr, ret) );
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

    int realw, realh;
    glfwGetFramebufferSize(window, &realw, &realh);
    *extent = clamp_extent(cap, realw, realh);

    VkSwapchainCreateInfoKHR create_info {
        .sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface          = surface,
        .minImageCount    = min_images,
        .imageFormat      = IMG_FORMAT,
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

/// fuck consider dissolving it
void init_chain_views( VkDevice dev,
                       uint32_t n_images,
                       VkImage *chain_images,
                       VkImageView *chain_views )
{
    for(int i=0; i < n_images; ++i) {
        make_2d_img_view( dev,
                          chain_images[i], IMG_FORMAT, VK_IMAGE_ASPECT_COLOR_BIT,
                          &chain_views[i]);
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

    window_ = glfwCreateWindow(600, 600, "Vulkan", nullptr, nullptr);

    glfwSetKeyCallback(window_, on_key);
    glfwSetMouseButtonCallback(window_, on_mouse_button);
    glfwSetCursorPosCallback(window_, on_mouse_move);
}

void init_renderpass(VkDevice dev) {
    dbg("init_renderpass\n");


    VkAttachmentDescription color_attachment {
        .format         = IMG_FORMAT,
        .samples        = VK_SAMPLE_COUNT_1_BIT,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
    };

    VkAttachmentReference colorAttachmentRef {// fuck camel
        .attachment    = 0,
        .layout        = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    };


    VkAttachmentDescription depth_attachment {
        .format         = DEPTH_IMG_FORMAT,
        .samples        = VK_SAMPLE_COUNT_1_BIT,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
    };

    VkAttachmentReference  depthAttachmentRef { // fuck camel
        .attachment = 1,
        .layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
    };

    VkSubpassDescription subpass {
        .pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount    = 1,     ///  ->  shader
        .pColorAttachments       = &colorAttachmentRef,
        .pDepthStencilAttachment = &depthAttachmentRef,
    };


    /// fuck the subpass dependency is probably not needed. see
    /// https://www.reddit.com/r/vulkan/comments/701qqz/vk_subpass_external_presentation_question/
    VkSubpassDependency dependency {
        .srcSubpass    = VK_SUBPASS_EXTERNAL,
        .dstSubpass    = 0,
        .srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                       | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                       | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
        .srcAccessMask = 0,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
                       | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
    };

    VkAttachmentDescription attachments[2] = {color_attachment, depth_attachment};


    VkRenderPassCreateInfo pass_info{
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = arrlen(attachments),
        .pAttachments    = attachments,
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

    VkPipelineShaderStageCreateInfo shader_stages[] = {vert_info, frag_info};

    VkVertexInputBindingDescription bind_descriptions[] =
        {vertex_bind_description, colour_bind_description, uv_bind_description};

    VkPipelineVertexInputStateCreateInfo vert_input_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount   = arrlen(bind_descriptions),
        .pVertexBindingDescriptions      = bind_descriptions,
        .vertexAttributeDescriptionCount = arrlen(attribute_description),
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
        .width  = (float)  extent.width,
//         .height = (float) -extent.height, //// fuck so that y goes up.
        .height = (float)  extent.height,
//         .minDepth = -1.0f, /// fuck! this has to be reflected in perspective matrix
        .minDepth = 0.0f, /// fuck! this has to be reflected in perspective matrix
        ////////////// fuck for some reason 0-1 is better than -1, 1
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
//         .polygonMode              = VK_POLYGON_MODE_LINE, //  here
//         .cullMode                 = VK_CULL_MODE_BACK_BIT,
        .cullMode                 = VK_CULL_MODE_NONE, /// fuck! turn that on when the matrices are settled and then order the vertices in the right order
        .frontFace                = VK_FRONT_FACE_CLOCKWISE,
//         .frontFace                = VK_FRONT_FACE_COUNTER_CLOCKWISE,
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
//         .logicOpEnable = VK_FALSE,
//         .logicOp = VK_LOGIC_OP_COPY, // what's that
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
        .pSetLayouts            = &descriptor_set_layout,
        .pushConstantRangeCount = 0,       //  Optional
        .pPushConstantRanges    = nullptr, //  Optional
    };

    exit_if( vkCreatePipelineLayout(dev, &layout_info, nullptr, &pipe_layout_) );

    VkPipelineDepthStencilStateCreateInfo depthStencil {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable       = VK_TRUE,
        .depthWriteEnable      = VK_TRUE,
        .depthCompareOp        = VK_COMPARE_OP_LESS,
//         .depthCompareOp        = VK_COMPARE_OP_LESS_OR_EQUAL,
//         .depthCompareOp        = VK_COMPARE_OP_NEVER,
//         .depthCompareOp        = VK_COMPARE_OP_ALWAYS,
//         .depthCompareOp        = VK_COMPARE_OP_GREATER,
//         .depthCompareOp        = VK_COMPARE_OP_GREATER_OR_EQUAL,
//         .depthCompareOp        = VK_COMPARE_OP_EQUAL,
        .depthBoundsTestEnable = VK_FALSE,
        .stencilTestEnable     = VK_FALSE,
    };


    VkGraphicsPipelineCreateInfo pipe_info {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount          = arrlen(shader_stages),
        .pStages             = shader_stages,
        .pVertexInputState   = &vert_input_info,
        .pInputAssemblyState = &assembly_info,
        .pViewportState      = &viewport_info,
        .pRasterizationState = &raster_info,
        .pMultisampleState   = &multisample_info,
        .pDepthStencilState  = &depthStencil,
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

void init_frambuffers( VkDevice      dev,         
                       VkImageView   chain_views[], uint32_t   n_views,
                       VkImageView   depth_img_view,
                       VkRenderPass  render_pass,   VkExtent2D extent,
                       VkFramebuffer *framebuffers )
{
    for (size_t i = 0; i < n_views; ++i) {
        VkImageView attachments[] = { chain_views[i], depth_img_view };

        VkFramebufferCreateInfo fb_info{
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                .renderPass      = render_pass,
                .attachmentCount = arrlen(attachments), // NOLINT
                .pAttachments    = attachments,
                .width           = extent.width,
                .height          = extent.height,
                .layers          = 1,
        };

        exit_if(
            vkCreateFramebuffer(dev, &fb_info, nullptr, &framebuffers[i]) );
    };
}

void init_cmdpool( VkDevice dev, 
                   uint32_t n_chain_images,
                   VkCommandPool   *cmdpool )
{
    dbg("init_cmdpool\n");
    VkCommandPoolCreateInfo pool_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = 0, /// hier Optional 
        .queueFamilyIndex = q_family_indices_[graphics],
    };
    exit_if ( vkCreateCommandPool(dev, &pool_info, nullptr, cmdpool) );
}

void init_cmdbuffers( VkDevice dev, 
                      uint32_t n_chain_images,
                      VkCommandPool    cmdpool,
                      VkCommandBuffer *cmdbufs )
{
    VkCommandBufferAllocateInfo alloc_info {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool        = cmdpool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = n_chain_images,
    };

    exit_if( vkAllocateCommandBuffers(dev, &alloc_info, cmdbufs) );
}

/// fuck when exactly does that need to happen? 
/// fuck I don't like the name. fill_cmdbuffers?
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
                        VkCommandBuffer  *cmdbufs
                        )
{
    dbg("record_cmdbuffers()\n");
    for (size_t i = 0; i < n_buffers; i++) {
        VkCommandBufferBeginInfo begin_info{};
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        exit_if( vkBeginCommandBuffer(cmdbufs[i], &begin_info) );

        VkClearValue clear_values[2] = {
            { .color = {{0.0f, 0.0f, 0.0f, 1.0f}} },
            { .depthStencil = {1.0f, 0}           }, //fuck
        };

        VkRenderPassBeginInfo pass_begin_info {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass      = render_pass,
            .framebuffer     = framebuffers[i],
            .renderArea      = { {0, 0}, extent },
            .clearValueCount = arrlen(clear_values),
            .pClearValues    = clear_values,
        };

        vkCmdBeginRenderPass(cmdbufs[i], &pass_begin_info, VK_SUBPASS_CONTENTS_INLINE);
        {
            vkCmdBindPipeline(cmdbufs[i], VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);

            /// fuck it doens't work
            VkBuffer bufs[] = {vertex_buf, colour_buf_, uv_buf_}; /// fuck globals
//             brk
//             VkDeviceSize offsets[] = {0, 1, 2};
            VkDeviceSize offsets[] = {0, 0, 0};
            vkCmdBindVertexBuffers(cmdbufs[i], 0, arrlen(offsets), bufs, offsets);

            vkCmdBindIndexBuffer(cmdbufs[i], vertex_idx_buf, 0, VK_INDEX_TYPE_UINT16);

            vkCmdBindDescriptorSets(cmdbufs[i], VK_PIPELINE_BIND_POINT_GRAPHICS,
                                    pipe_layout, 0, 1, &descriptor_sets[i], 0, nullptr);

            //         vkCmdDraw(cmdbufs[i], 3, 1, 0, 0);
            //         // fuck global
            vkCmdDrawIndexed(cmdbufs[i], n_vertex_idxs_, 1, 0, 0, 0);

        }
        vkCmdEndRenderPass(cmdbufs[i]);

        exit_if( vkEndCommandBuffer(cmdbufs[i]) );
    }
}

/// fuck camel globals
void createDepthResources( VkDevice dev, VkExtent2D extent,
                           VkImage *depth_img,
                           VkDeviceMemory *depth_img_mem,
                           VkImageView *depth_img_view )
{
    createImage(extent.width, extent.height, DEPTH_IMG_FORMAT, VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                depth_img, depth_img_mem);

    make_2d_img_view(dev, *depth_img, DEPTH_IMG_FORMAT, VK_IMAGE_ASPECT_DEPTH_BIT,
                     depth_img_view);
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

/// fuck camel globals
void init_uniform_buffers( uint32_t n_buf,
                           VkBuffer uniform_buf[],
                           VkDeviceMemory uniform_buf_mem[] )
{
    VkDeviceSize size = sizeof(UBO); /// fuck this is probably wrong

    //// fuck we probably should allocate all the memory in one call, no?
    for (; n_buf > 0; --n_buf) {
        make_buf( physical_device_, device_,  /// fuck globals
                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, SHARED_MEM_PROPS,
                  size, uniform_buf++, uniform_buf_mem++ );
    }
}

/// fuck camel globals  perhaps integrate in calling function
void init_descriptor_pool( VkDevice dev, uint32_t n,
                           VkDescriptorPool *pool )
{
    _assert(n != -1);

    VkDescriptorPoolSize pool_size[2] {
        { .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         .descriptorCount = n, },
        { .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = n, }
    };

    VkDescriptorPoolCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = n,
        .poolSizeCount = arrlen(pool_size),
        .pPoolSizes    = pool_size,
    };

    exit_if( vkCreateDescriptorPool(dev, &info, nullptr, pool) );
}

void init_descriptor_sets( VkDevice              dev,
                           VkDescriptorPool      descriptor_pool,
                           VkDescriptorSetLayout descriptor_set_layout,
                           const    VkBuffer     uniform_bufs[],
                           VkSampler             sampler,
                           VkImageView           img_view,
                           uint32_t              n_layouts,
                           VkDescriptorSet       descriptor_sets[] )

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

        VkDescriptorImageInfo image_info{
            .sampler     = sampler,
            .imageView   = img_view,
            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        };

        VkWriteDescriptorSet write_sets[2] {
          { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet           = descriptor_sets[i],
            .dstBinding       = 0,
            .dstArrayElement  = 0,
            .descriptorCount  = 1,
            .descriptorType   = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo      = &buffer_info,
          },
          { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = descriptor_sets[i],
            .dstBinding      = 1,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo      = &image_info,
          }
        };

        vkUpdateDescriptorSets(dev, arrlen(write_sets), write_sets, 0, nullptr);
    }
}



/// fuck move to util or scrp
/// used in staging
VkCommandBuffer beginSingleTimeCommands(VkDevice dev, VkCommandPool cmdpool) {
    VkCommandBufferAllocateInfo allocInfo {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool        = cmdpool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };

    VkCommandBuffer cmdbuf;
    vkAllocateCommandBuffers(dev, &allocInfo, &cmdbuf);

    VkCommandBufferBeginInfo beginInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };

    vkBeginCommandBuffer(cmdbuf, &beginInfo);

    return cmdbuf;
}

/// fuck camel and shit name
void endSingleTimeCommands( VkDevice dev, VkQueue q,
                            VkCommandPool cmdpool, VkCommandBuffer cmdbuf )
{
    vkEndCommandBuffer(cmdbuf);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmdbuf;

    vkQueueSubmit(q, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(q);

    vkFreeCommandBuffers(dev, cmdpool, 1, &cmdbuf);
}

/// fuck camel globals
void transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout) {
    VkCommandBuffer commandBuffer = beginSingleTimeCommands(device_, cmdpool_);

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
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    }
    /// fuck this we don't need when we have a staging buffer
    else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    }
    else {
        err_exit("unsupported layout transition!");
    }

    vkCmdPipelineBarrier( commandBuffer,
            sourceStage, destinationStage,
            0,
            0, nullptr,
            0, nullptr,
            1, &barrier );

    endSingleTimeCommands(device_, graphics_queue_, cmdpool_, commandBuffer);
}

/// fuck camel globals arg returns
void createTextureImage() {
    int w = 3; 
    int h = 3;
    VkDeviceSize img_sze = w * h * 4;
    char img[w][h][4]; /// fuck [w][h] or [h][w]

    int i;
    for (i=0; i<h; ++i)  {
        for (int j=0; j<w; ++j) {
            img[i][j][0] = 255;
            img[i][j][1] = 255;
            img[i][j][2] = 255;
            img[i][j][3] = 255;
        }
    }

    i=0;
        for (int j=0; j<w; ++j) {
            img[i][j][0] = 255;
            img[i][j][1] = 0;
            img[i][j][2] = 0;
            img[i][j][3] = 255;
        }

    i=1;
        for (int j=0; j<w; ++j) {
            img[i][j][0] = 0;
            img[i][j][1] = 255;
            img[i][j][2] = 0;
            img[i][j][3] = 255;
        }

    i=2;
        for (int j=0; j<w; ++j) {
            img[i][j][0] = 0;
            img[i][j][1] = 0;
            img[i][j][2] = 255;
            img[i][j][3] = 255;
        }
            
    VkImageUsageFlags usage =   VK_IMAGE_USAGE_TRANSFER_DST_BIT
                              | VK_IMAGE_USAGE_SAMPLED_BIT;

    createImage(w, h, VK_FORMAT_R8G8B8A8_SRGB, 
//                 VK_IMAGE_TILING_OPTIMAL,   // this needs a staging buffer
                VK_IMAGE_TILING_LINEAR, // fuck this is not optimal, but we can write directly into it
                usage, SHARED_MEM_PROPS, 
                &texture_image_, &texture_image_mem_);



    void *data;
    vkMapMemory(device_, texture_image_mem_, 0, img_sze, 0, &data);
    memcpy(data, img, img_sze);
    vkUnmapMemory(device_, texture_image_mem_);

    transitionImageLayout(texture_image_, VK_FORMAT_R8G8B8A8_SRGB,
                          VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    /// fuck impl staging buffer 
//     transitionImageLayout(texture_image_, VK_FORMAT_R8G8B8A8_SRGB,
//                           VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//     copyBufferToImage(stagingBuffer, textureImage, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));
//     transitionImageLayout(texture_image_, VK_FORMAT_R8G8B8A8_SRGB,
//                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
//     vkDestroyBuffer(device, stagingBuffer, nullptr);
//     vkFreeMemory(device, stagingBufferMemory, nullptr);

}


/// fuck same as init_chain_views? - yes
/// fuck camel 
//

/// fuck camel
void createTextureSampler(VkDevice dev, VkSampler *sampler) {
    VkSamplerCreateInfo samplerInfo {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
//         .magFilter               = VK_FILTER_LINEAR,
//         .minFilter               = VK_FILTER_LINEAR,
        .magFilter               = VK_FILTER_NEAREST,
        .minFilter               = VK_FILTER_NEAREST,
        .mipmapMode              = VK_SAMPLER_MIPMAP_MODE_LINEAR,
//         .addressModeU            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
//         .addressModeV            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
//         .addressModeW            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeU            = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeV            = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeW            = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .mipLodBias              = 0.0f,
        // fuck need to query device capabilities for VkPhysicalDeviceFeatures deviceFeatures.samplerAnisotropy = VK_TRUE;
        .anisotropyEnable        = VK_FALSE,
        // fuck maximum needs to be queried through vkGetPhysicalDeviceProperties properties.limits.maxSamplerAnisotropy;
        .maxAnisotropy           = 1,
        .compareEnable           = VK_FALSE,
        .compareOp               = VK_COMPARE_OP_ALWAYS,
        .minLod                  = 0.0f,
        .maxLod                  = 0.0f,
        .borderColor             = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
        .unnormalizedCoordinates = VK_FALSE,
    };

    exit_if( vkCreateSampler(dev, &samplerInfo, nullptr, sampler) );
}


void clean_swapchain() {
    vkDeviceWaitIdle(device_);

    vkDestroyImageView(device_, depthImageView, nullptr);
    vkDestroyImage(device_, depthImage, nullptr);
    vkFreeMemory(device_, depthImageMemory, nullptr);

    for (int i=0; i < n_chain_images_; i++)
        vkDestroyFramebuffer(device_, framebuffers_[i], nullptr);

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

    vkFreeCommandBuffers(device_, cmdpool_, n_chain_images_, cmdbuffers_);
    vkDestroyCommandPool(device_, cmdpool_, nullptr);


    clean_swapchain();

    vkDestroySampler(device_, texture_sampler_, nullptr);
    vkDestroyImage(device_, texture_image_, nullptr);
    vkFreeMemory(device_, texture_image_mem_, nullptr);
    vkDestroyImageView(device_, texture_image_view_, nullptr);

    vkDestroyDescriptorSetLayout(device_, descriptor_set_layout_, nullptr);

    vkDestroyBuffer(device_, vertex_buf_, nullptr);
    vkFreeMemory(device_, vertex_buf_mem_, nullptr);

    vkDestroyBuffer(device_, vertex_idx_buf_, nullptr);
    vkFreeMemory(device_, vertex_idx_buf_mem_, nullptr);

    vkDestroyBuffer(device_, colour_buf_, nullptr);
    vkFreeMemory(device_, colour_buf_mem_, nullptr);

    vkDestroyBuffer(device_, uv_buf_, nullptr);
    vkFreeMemory(device_, uv_buf_mem_, nullptr);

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

    auto f = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance_,
                                                                         "vkDestroyDebugUtilsMessengerEXT");
    if (f != nullptr) f(instance_, debug_messenger_, nullptr);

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

    init_chain_views(device_, n_chain_images_, chain_images_, chain_views_);

    /// fuck: Viewport and scissor rectangle size is specified during graphics
    /// pipeline creation, so the pipeline also needs to be rebuilt. 
    /// !! fuck It is possible to avoid recreating this by using dynamic state 
    /// for the viewports and scissor rectangles.
    init_pipeline(device_, descriptor_set_layout_, extent_);

    createDepthResources(device_, extent_, &depthImage, &depthImageMemory, &depthImageView); // fuck camel

    init_frambuffers(device_,
                     chain_views_, n_chain_images_, depthImageView,
                     render_pass_, extent_,
                     framebuffers_);

    if (first_run) {
        init_cmdpool(device_, n_chain_images_, &cmdpool_);

        init_cmdbuffers(device_, n_chain_images_, cmdpool_, cmdbuffers_);


        /// fuck clean up
        createTextureImage();
        make_2d_img_view(device_, texture_image_, 
                         VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT,
                        &texture_image_view_);

        createTextureSampler(device_, &texture_sampler_);

        init_descriptor_pool(device_, n_chain_images_, &descriptor_pool_);

        init_uniform_buffers(n_chain_images_, uniform_bufs_, uniform_bufs_mem_);

        init_descriptor_sets(device_,         descriptor_pool_, descriptor_set_layout_,
                             uniform_bufs_,   texture_sampler_, texture_image_view_,
                             n_chain_images_, descriptor_sets_);
    }
    else {
        /// we have to either reset the whole cmdpool before reuse 
        /// or set a cmd_buffer_reuse flag on it
        vkResetCommandPool(device_, cmdpool_, 0);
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
    VkDescriptorSetLayoutBinding ubo_layout_binding {
        .binding = 0,
        .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT,
    };


    VkDescriptorSetLayoutBinding sampler_layout_binding {
        .binding            = 1,
        .descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount    = 1,
        .stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT,
        .pImmutableSamplers = nullptr,
    };

    VkDescriptorSetLayoutBinding bindings[2] = {ubo_layout_binding, sampler_layout_binding};

    VkDescriptorSetLayoutCreateInfo layout_info {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = arrlen(bindings),
        .pBindings    = bindings,
    };

    exit_if( vkCreateDescriptorSetLayout(device_, &layout_info, nullptr, descriptor_set_layout) );
}

//// fuck! init and bind color, uv, tangent, normal buffers
void init_vertex_buffer( VkPhysicalDevice pdev, VkDevice dev,
                         int nv, const vec3 *vertices,
                         const vec3 *colours,
                         const vec2 *uvs,
                         VkBuffer *vertex_buf, VkDeviceMemory *vertex_buf_mem,
                         VkBuffer *colour_buf, VkDeviceMemory *colour_buf_mem,
                         VkBuffer *uv_buf,     VkDeviceMemory *uv_buf_mem
                         )
{
    VkDeviceSize vertex_size = nv*sizeof(vec3);
    VkDeviceSize colour_size = nv*sizeof(vec3);
    VkDeviceSize uv_size     = nv*sizeof(vec2);


    /// fuck only works with shared memory 
    make_buf(pdev, dev, 
             VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, SHARED_MEM_PROPS,
             vertex_size,  vertex_buf, vertex_buf_mem);

    make_buf(pdev, dev, 
             VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, SHARED_MEM_PROPS,
             colour_size,  colour_buf, colour_buf_mem);

    make_buf(pdev, dev, 
             VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, SHARED_MEM_PROPS,
             uv_size,  uv_buf, uv_buf_mem);

    void *data;
    vkMapMemory(dev, *vertex_buf_mem, 0, vertex_size, 0, &data);
    memcpy(data, vertices, vertex_size);
    vkUnmapMemory(dev, *vertex_buf_mem);

    vkMapMemory(dev, *colour_buf_mem, 0, colour_size, 0, &data);
    memcpy(data, colours, colour_size);
    vkUnmapMemory(dev, *colour_buf_mem);

    vkMapMemory(dev, *uv_buf_mem, 0, uv_size, 0, &data);
    memcpy(data, uvs, uv_size);
    vkUnmapMemory(dev, *uv_buf_mem);
}

void init_vertex_index_buffer( VkPhysicalDevice pdev, VkDevice dev,
                               int ni, const uint16_t *vertex_indices,
                               VkBuffer       *vertex_idx_buf, 
                               VkDeviceMemory *vertex_idx_buf_mem )
{
    VkBufferUsageFlags usage =   VK_BUFFER_USAGE_TRANSFER_DST_BIT // fuck? why transfer
                               | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;

    VkDeviceSize size = ni*sizeof(uint16_t);

    make_buf(pdev, dev, usage, SHARED_MEM_PROPS,
             size, vertex_idx_buf, vertex_idx_buf_mem);

    void *data;
    vkMapMemory(dev, *vertex_idx_buf_mem, 0, size, 0, &data);
    memcpy(data, vertex_indices, size);
    vkUnmapMemory(dev, *vertex_idx_buf_mem);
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

    if (enable_validation) init_debug_msgs(instance_, &debug_messenger_);

    dbg("glfwCreateWindowSurface\n");
    exit_if( glfwCreateWindowSurface(instance_, window_, NULL, &surface_) );

    select_physical_device(surface_, instance_,
                           q_family_indices_, &present_mode_, &physical_device_);

    /// a logical device is a collection of activated features from a physical device:
    ///  i.e. queue_families, device extensions
    init_logical_device_and_queues( physical_device_, q_family_indices_,
                                    &graphics_queue_, &presenting_queue_, &device_ );

    init_renderpass(device_);

    /// fuck what shall we do with the bufmem
    fuck_model(&n_vertices_, &vertices_, &vertex_colours_, &uvs_, 
               &n_vertex_idxs_, &vertex_indices_);

    init_vertex_buffer( physical_device_, device_,
                        n_vertices_, vertices_, vertex_colours_, uvs_,
                        &vertex_buf_, &vertex_buf_mem_,
                        &colour_buf_, &colour_buf_mem_,
                        &uv_buf_, &uv_buf_mem_
                        );

    init_vertex_index_buffer( physical_device_, device_,
                              n_vertex_idxs_, vertex_indices_,
                              &vertex_idx_buf_, &vertex_idx_buf_mem_ );

    init_descriptor_set_layout(&descriptor_set_layout_);


    // fuck args and return vals
    reinit_chain_and_dependencies();


    init_semaphores(device_);
}

#include <math.h>
/// fuck camel globals what not
/// fuck this all is wasteful
void updateUniformBuffer(uint32_t currentImage) {
    UBO ubo;
    double t = glfwGetTime();
    float t_ =  sin(t);
    float t2_ =  sin(2*glfwGetTime());
    float t7_ =  sin(7*glfwGetTime());
    float aspect_ratio = extent_.width/(float) extent_.height;
//     float clipnear = 0.09f; /// fuck, what is good?
//     float clipfar  = 10.0f;
//     float fov = halfpi;
//     /// 

    load_id4(ubo.M);

    mat4 rotx, roty, rotz;
    load_id4(rotx);
    load_id4(roty);
    load_id4(rotz);
//     ubo.M[1][1] = 0.5;
//     ubo.M[2][2] = 0.5;
//     ubo.M[3][3] = 0.5;

    quaternion qrotx;
    quaternion qroty;
    quaternion qrotz;
    eulerquat(0.5*t, 1.0, 0.0, 0.0, qrotx);
    eulerquat(0.5*t, 0.0, 1.0, 0.0, qroty);
    eulerquat(0.5*t, 0.0, 0.0, 1.0, qrotz);

    quatrot_mat4(qrotx, rotx, rotx);
    quatrot_mat4(qroty, roty, roty);
    quatrot_mat4(qrotz, rotz, rotz);

//     printquat(qrotx);
//     printquat(qroty);
//     printquat(qrotz);

//     dbg("% f\n", 0.5*t);
//     printf("\n");
//     printmat4(rotx);
//     printf("\n");
//     printmat4(roty);
//     printf("\n");
//     printmat4(rotz);
//     printf("\n");

    cpmat4(rotz, ubo.M);

//     quatrot_mat4(qrotx, ubo.M, ubo.M);
//     ubo.M[1][0] *= -1;
//     ubo.M[1][2] *= -1;
//     printmat4(ubo.M);

//     vec3 t {2*t2_,3*t7_,5.f+5.f*t_};
//     float z = 1.0f+0.95f*t_;
//
    float z = 0.5f+0.35f*t_;
    vec3 v {0.0,0.0,z};
    load_translation(v, ubo.V);
//     load_id4(ubo.V);
//     dbg("% f\n", z);

    /// wrong !
//     load_perspective(aspect_ratio, 10.0f, 0.1f, ubo.P); // fov, clipnear, clipfar, ubo.M); load_id4(ubo.M); // fov, clipnear, clipfar, ubo.M);
    load_perspective(aspect_ratio, 0.1f, 10.9f, ubo.P); // fov, clipnear, clipfar, ubo.M); load_id4(ubo.M); // fov, clipnear, clipfar, ubo.M);

//     UniformBufferObject fubo{};
//     fubo.model = rotate(glm::mat4(1.0f), t_ * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
//     fubo.view = glm::translate(glm::mat4(1.0f),glm::vec3(0.0f, 0.0f,-2.0));
// ///     fubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
//     fubo.proj = glm::perspective((float) halfpi, aspect_ratio, 0.1f, 10.0f);
//     fubo.proj[1][1] *= -1;

    void *data;
    vkMapMemory(device_, uniform_bufs_mem_[currentImage], 0, sizeof(UBO), 0, &data);

//     memcpy(data, &fubo, sizeof(UBO));
    memcpy(data, &ubo, sizeof(UBO));

    vkUnmapMemory(device_, uniform_bufs_mem_[currentImage]);
}

void draw() {
//     dbg("draw()\n");
    vkWaitForFences(device_, 1, &frame_fence_[frame_], VK_TRUE, UINT64_MAX);

    uint32_t idx;
    VkResult res;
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

    // fuck camel
    updateUniformBuffer(idx); /// fuck where exactly does that need to go?
    
    /// fuck doesn't this imply the other fences?
    if (chain_fence_[idx] != VK_NULL_HANDLE)
        vkWaitForFences(device_, 1, &chain_fence_[idx], VK_TRUE, UINT64_MAX);

    // Mark the image as now being in use by this frame
    chain_fence_[idx] = frame_fence_[frame_]; /// fuck isn't this trivially 'signaled' at this point?

    /// we want to wait before writing to the color attachment
    /// fuck, if we only use one, why have an array
    VkSemaphore wait_semaphores[]   = { image_available_[frame_] };
    VkPipelineStageFlags wait_mask[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

    /// fuck, if we only use one, why have an array
    VkSemaphore signal_semaphores[1] = { render_finished_[frame_] };

    ///FUCK fuck search for waitStages[] in tutorial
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

    frame_ = (frame_ + 1) % N_FLYING_FRAMES;
}
