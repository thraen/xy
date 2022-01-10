#include "globals.h"
#include "logging.h"
#include "shader.h"

#define VK_USE_PLATFORM_LINUX_KHR    //// #define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_LINUX     //// #define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <string.h>

/// fuck put teh consts!
/// fuck we are reloading the shaders somewhere down reinit_chain_and_dependencies
/// fuck look at those:
///    https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples#swapchain-image-acquire-and-present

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
uint32_t n_chain_images_;    /// this will be filled with actual number of swap chain imgs 
static VkImage          chain_images_[BUFSIZE_CHAIN];
static VkImageView      chain_views_[BUFSIZE_CHAIN]; // one image view per image in chain
static VkFramebuffer    framebuffers_[BUFSIZE_CHAIN]; // one framebuffer per image view
static VkCommandBuffer  cmdbuffers_[BUFSIZE_CHAIN]; /// one cmd buffer per frame buffer in chain

enum {graphics, presenting};
uint32_t q_family_indices_[2] = {
        [graphics]   = UINT32_MAX,
        [presenting] = UINT32_MAX
};

static VkPresentModeKHR   present_mode_;

static VkExtent2D extent_;

static VkRenderPass     render_pass_;
static VkPipelineLayout pipe_layout_;
// static VkPipelineCache  pipe_cache_; // fuck need?
static VkPipeline       pipe_;

const int N_FLYING_FRAMES = 2;
VkSemaphore image_available_[N_FLYING_FRAMES];
VkSemaphore render_finished_[N_FLYING_FRAMES];
VkFence frame_fence_[N_FLYING_FRAMES]; /// fence frames against being accessed by us multiple times

/// fuck? doesn't this one also also fence against above? do we really need both?
//// these don't need to be destroyed, since they take the values of frame_fence_
VkFence chain_fence_[BUFSIZE_CHAIN]; /// fence chain images against being used as frames more than once

VkFence imagesInFlight;
int frame_ = 0; /// the frame of the N_FLYING_FRAMES we are currently operating on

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


bool select_present_mode(VkPhysicalDevice device, VkSurfaceKHR surface, 
                         VkPresentModeKHR *ret)
{
    uint32_t n;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface_, &n, nullptr);
    if (n == 0) return false;

    /// this one is guaranteed to be available, we may prefer another ... 
    *ret = VK_PRESENT_MODE_FIFO_KHR;

    /// fuck low latency but not so energy efficient
    VkPresentModeKHR prefered_mode = VK_PRESENT_MODE_MAILBOX_KHR;

    VkPresentModeKHR modes[n];
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface_, &n, modes);

    for (int i=0; i<n; ++i) {
        if (modes[i]  == prefered_mode) {
            *ret = modes[i];
            break;
        }
    }
    return true;
}

bool q_familiy_idxs_initialized(uint32_t* q_family_indices_){
    return    q_family_indices_[graphics]   < UINT32_MAX
           && q_family_indices_[presenting] < UINT32_MAX;
}

const char* REQUIRED_EXTENSIONS[1] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

//fuck move to helpers
bool select_q_family_indices(VkPhysicalDevice device, VkSurfaceKHR surface,
                             uint32_t* indices) {
    uint32_t n = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &n, nullptr);

    VkQueueFamilyProperties qfamily_properties[n];
    vkGetPhysicalDeviceQueueFamilyProperties(device, &n, qfamily_properties);

    for (int i=0; i<n; ++i) {
        /// We need to find at least one queue family that supports VK_QUEUE_GRAPHICS_BIT
        /// fuck does it matter which one?
        if (qfamily_properties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
            indices[graphics] = i;

        /// We also need to find at least one queue family that supports presenting
        /// to the surface provided
        VkBool32 supports_presenting = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &supports_presenting);
        if (supports_presenting)
            indices[presenting] = i;
    }

    return q_familiy_idxs_initialized(indices);
}

void init_instance(bool enable_validation) {
    dbg("init_instance\n");
    VkApplicationInfo           appinfo{};
    appinfo.sType               = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appinfo.pApplicationName    = "xy";
    appinfo.applicationVersion  = VK_MAKE_VERSION(1, 0, 0);
    appinfo.pEngineName         = "xy";
    appinfo.engineVersion       = VK_MAKE_VERSION(1, 0, 0);
    appinfo.apiVersion          = VK_API_VERSION_1_0; // fuck 1.0??

    VkInstanceCreateInfo        createinfo{};
    createinfo.sType            = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createinfo.pApplicationInfo = &appinfo;

    uint32_t n_ext = 0;
    const char** exts;
    exts = glfwGetRequiredInstanceExtensions(&n_ext);
    if (!exts)
        err_exit("glfwGetRequiredInstanceExtensions failed");

    createinfo.enabledExtensionCount    = n_ext;
    createinfo.ppEnabledExtensionNames  = exts;
    createinfo.enabledLayerCount        = 0;

    if (enable_validation) {
        // do we crash if the validation layers aren't supported by platform?
        const char *layers[1] = { "VK_LAYER_KHRONOS_validation" };
        createinfo.enabledLayerCount = arrlen(layers);
        createinfo.ppEnabledLayerNames = layers;
    }
    else
        createinfo.enabledLayerCount = 0;

    exit_if( vkCreateInstance(&createinfo, nullptr, &instance_) ) ;
}

// fuck move to helpers
bool check_device_extensions(VkPhysicalDevice device) {
    uint32_t n_available_ext;
    exit_if( vkEnumerateDeviceExtensionProperties(device, nullptr, &n_available_ext, nullptr) );

    exit_if(n_available_ext == 0);

    dbg(" (has %d available exts)", n_available_ext);
    VkExtensionProperties available_exts[n_available_ext];
    vkEnumerateDeviceExtensionProperties(device, nullptr, &n_available_ext, available_exts);

    bool chk;
    for (int i=0; i < arrlen(REQUIRED_EXTENSIONS); ++i) {
        chk = false;
        for (int j=0; j < n_available_ext; ++j) {
            if( !strcmp(REQUIRED_EXTENSIONS[i], available_exts[j].extensionName) ) {
                chk = true; break;
            }
        }
        if (!chk) break;
    }
    return chk;
}

/// fuck  we just select the first device that can do what we want.
/// in another order this might well be a mesa software impl, so 
/// this whole code is just shit and we could just almost as well
/// take the first card that we find.
void select_physical_device(VkSurfaceKHR surface) {
    dbg("select_physical_device\n");
    uint32_t n_devices = 0;
    vkEnumeratePhysicalDevices(instance_, &n_devices, nullptr);

    dbg("we found %u physical vulcan devices.\n", n_devices);

    if (n_devices == 0)
        err_exit("failed to find GPUs with Vulkan support!");

    VkPhysicalDevice devices[n_devices];
    vkEnumeratePhysicalDevices(instance_, &n_devices, devices);

    for (int i = 0; i < n_devices; ++i) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);

        dbg(" checking device %d: %s:\n", i, props.deviceName);

        bool good_queues = select_q_family_indices(devices[i], surface,
                                                   q_family_indices_);
        dbg(" good_queues_ %d", good_queues);

        bool good_exts = check_device_extensions(devices[i]);
        dbg(" good_exts %d\n", good_exts);

        /// we now know that we have swapchain support since we required it in 
        /// last step. now look for suitable swap chain properties

        // fuck consider moving that  to init_swap_chain?
        //  -> is it 1time only and is it relevant for device selection
        bool good_present_mode = select_present_mode(devices[i], surface,
                                                     &present_mode_);
        dbg(" good_present_mode %d\n", good_present_mode);

        if (good_queues && good_exts && good_present_mode) {
            dbg(" using device %d\n", i);
            physical_device_ = devices[i];
            break;
        }
    }

    if (physical_device_ == nullptr)
        err_exit("failed to find physical device");
}

/// fuck shorten
void init_logical_device() {
    dbg("init_logical_device\n");
    /// we activate both graphics and present queue families on the logical 
    /// device these could be (and probably are) the same, in which case we 
    /// _must_ only activate the unique one.
    uint32_t n_qs = q_family_indices_[graphics] != q_family_indices_[presenting] ?
        2 : 1;
    VkDeviceQueueCreateInfo q_create_infos[n_qs];

    float queuePriority = 1.0;
    for (int i=0; i<n_qs; ++i) {
        VkDeviceQueueCreateInfo q_create_info {};

        q_create_info.sType             = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q_create_info.queueFamilyIndex  = (i == 0) ?
              q_family_indices_[graphics]
            : q_family_indices_[presenting];
        q_create_info.queueCount        = 1;
        q_create_info.pQueuePriorities  = &queuePriority;

        q_create_infos[i] = q_create_info;
    }

    VkPhysicalDeviceFeatures device_features {};

    VkDeviceCreateInfo device_create_info {
        .sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount    = n_qs,
        .pQueueCreateInfos       = q_create_infos,
        .enabledExtensionCount   = arrlen(REQUIRED_EXTENSIONS),
        .ppEnabledExtensionNames = REQUIRED_EXTENSIONS,
        .pEnabledFeatures        = &device_features,
    };

    exit_if( vkCreateDevice(physical_device_, &device_create_info, nullptr, &device_) );

    vkGetDeviceQueue(device_, q_family_indices_[graphics],   0, &graphics_queue_  );
    vkGetDeviceQueue(device_, q_family_indices_[presenting], 0, &presenting_queue_);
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
//         exit_if( vkCreateImageView(dev, &create_info, nullptr, imgv) );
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

/// fuck most of the structs here are constant
void init_pipeline(VkDevice dev, VkExtent2D extent) {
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
        .vertexBindingDescriptionCount   = 0,
        .pVertexBindingDescriptions      = nullptr,
        .vertexAttributeDescriptionCount = 0,
        .pVertexAttributeDescriptions    = nullptr,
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
        .setLayoutCount         = 0,       //  Optional
        .pSetLayouts            = nullptr, //  Optional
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
    for (size_t i = 0; i < n_views; i++) {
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
void record_cmdbuffers( VkCommandBuffer *cmdbuffers,
                        VkFramebuffer *framebuffers,
                        uint32_t n_buffers, // one cmdbuffer per framebuffer
                        VkRenderPass render_pass,
                        VkExtent2D extent,
                        VkPipeline pipe )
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
        vkCmdDraw(cmdbuffers[i], 3, 1, 0, 0);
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

    /// initialize unsignaled
    memset(chain_fence_, VK_NULL_HANDLE, sizeof(chain_fence_));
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
    dbg("reinit_chain_and_dependencies\n");
    if (chain_) clean_swapchain();

    init_swap_chain(physical_device_, surface_, window_, device_, &extent_);

    init_image_views(device_, n_chain_images_, chain_images_, chain_views_);

    /// fuck: Viewport and scissor rectangle size is specified during graphics
    /// pipeline creation, so the pipeline also needs to be rebuilt. 
    /// !! fuck It is possible to avoid recreating this by using dynamic state 
    /// for the viewports and scissor rectangles.
    init_pipeline(device_, extent_);

    init_frambuffers(device_, chain_views_, n_chain_images_, render_pass_, extent_);

    /// that does not have to be recreated on resize. it's easier to just do it.
    init_cmdpool_and_buffers(device_, n_chain_images_, &cmdpool_, cmdbuffers_);

    record_cmdbuffers(cmdbuffers_,  framebuffers_, n_chain_images_, 
                      render_pass_, extent_,       pipe_);
}

void init_graphics(bool enable_validation) {
    dbg("init_graphics\n");

    init_glfw_window(); /// fuck does this have to come first?

    /// fuck: the create and select functions should return the thing that they create
    init_instance(enable_validation);

    /// fuck do it 
    //  https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Physical_devices_and_queue_families
    //    search setupDebugMessenger()
    //
    //     set_up_debug_logging();

    dbg("glfwCreateWindowSurface\n");
    if (glfwCreateWindowSurface(instance_, window_, NULL, &surface_) != VK_SUCCESS)
        err_exit("glfwCreateWindowSurface(instance_, window_, NULL, &surface_) != VK_SUCCESS");

    select_physical_device(surface_);

    /// a logical device is a collection of activated features from a physical device:
    ///  i.e. queue_families, device extensions
    init_logical_device();

    init_renderpass(device_);

    reinit_chain_and_dependencies();

    init_semaphores(device_);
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

    
    /// we want to wait before writing to the color attachment
        // fuck, if we only use one, why have an array
    VkSemaphore wait_semaphores[]   = { image_available_[frame_] };
    VkPipelineStageFlags wait_mask[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

        // fuck, if we only use one, why have an array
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
