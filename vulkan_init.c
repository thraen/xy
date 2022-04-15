#include "globals.h"
#include "vulkan_init.h"

#include "string.h"

/// there are instance extensions,  device extensions, layer extensions, device-layer extensions
static const char* REQUIRED_DEVICE_EXTENSIONS[1] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

int select_present_mode(VkPhysicalDevice device, VkSurfaceKHR surface, 
                         VkPresentModeKHR *ret)
{
    uint32_t n;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &n, NULL);
    if (n == 0) return 0;

    /// this one is guaranteed to be available, we may prefer another ... 
    *ret = VK_PRESENT_MODE_FIFO_KHR;

    /// low latency but not so energy efficient
//     VkPresentModeKHR prefered_mode = VK_PRESENT_MODE_MAILBOX_KHR;
    VkPresentModeKHR prefered_mode = VK_PRESENT_MODE_FIFO_KHR;

    VkPresentModeKHR modes[n];
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &n, modes);

    for (int i=0; i<n; ++i) {
        if (modes[i]  == prefered_mode) {
            *ret = modes[i];
            break;
        }
    }
    return 1;
}

int q_familiy_idxs_initialized(uint32_t* q_family_indices){
    return    q_family_indices[graphics]   < UINT32_MAX
           && q_family_indices[presenting] < UINT32_MAX;
}

int select_q_family_indices(VkPhysicalDevice device, VkSurfaceKHR surface,
                             uint32_t* indices) {
    uint32_t n = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &n, NULL);

    VkQueueFamilyProperties qfamily_properties[n];
    vkGetPhysicalDeviceQueueFamilyProperties(device, &n, qfamily_properties);

    for (int i=0; i<n; ++i) {
        /// We need to find at least one queue family that supports VK_QUEUE_GRAPHICS_BIT
        /// fuck does it matter which one?
        if (qfamily_properties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
            indices[graphics] = i;

        /// We also need to find at least one queue family that supports presenting
        /// to the surface provided
        VkBool32 supports_presenting = 0;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &supports_presenting);
        if (supports_presenting)
            indices[presenting] = i;
    }

    return q_familiy_idxs_initialized(indices);
}

int check_device_extensions(VkPhysicalDevice device) {
    uint32_t n_available_ext;
    exit_if( vkEnumerateDeviceExtensionProperties(device, NULL, &n_available_ext, NULL) );

    exit_if(n_available_ext == 0);

    dbg(" (has %d available exts)", n_available_ext);
    VkExtensionProperties available_exts[n_available_ext];
    vkEnumerateDeviceExtensionProperties(device, NULL, &n_available_ext, available_exts);

    int chk;
    for (int i=0; i < arrlen(REQUIRED_DEVICE_EXTENSIONS); ++i) {
        chk = 0;
        for (int j=0; j < n_available_ext; ++j) {
            if( !strcmp(REQUIRED_DEVICE_EXTENSIONS[i], available_exts[j].extensionName) ) {
                chk = 1; break;
            }
        }
        if (!chk) break;
    }
    return chk;
}

/// fuck do this
// typedef VkResult (*Vulkan_dbg_callback)( VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
//                       VkDebugUtilsMessageTypeFlagsEXT messageType,
//                       const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
//                       void* pUserData );

static VKAPI_ATTR VkBool32 VKAPI_CALL
debug_callback( VkDebugUtilsMessageSeverityFlagBitsEXT      messageSeverity,
                VkDebugUtilsMessageTypeFlagsEXT             messageType,
                const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                void* pUserData )
{
    err("\nvksay: %s\n\n", pCallbackData->pMessage);
    return VK_FALSE;
}

void make_debug_create_info(VkDebugUtilsMessengerCreateInfoEXT *info)
{
    info->sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

    info->messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT
                         |  VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT 
//                          |  VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT
//                          |  VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT // fuck
                         ;

    info->messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT    
                         |  VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT  
                         |  VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

    info->pNext = NULL;  // The Vulkan spec states: pNext must be NULL
    info->flags = 0;     // The Vulkan spec states: flags must be 0

    info->pfnUserCallback = debug_callback;
}


void init_instance( int enable_validation, 
                    uint32_t n_required_exts, const char **required_exts,
                    VkInstance *ret )
{
    dbg("init_instance\n");
    VkApplicationInfo           appinfo = {};
    appinfo.sType               = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appinfo.pApplicationName    = "xy";
    appinfo.applicationVersion  = VK_MAKE_VERSION(1, 0, 0);
    appinfo.pEngineName         = "xy";
    appinfo.engineVersion       = VK_MAKE_VERSION(1, 0, 0);
    appinfo.apiVersion          = VK_API_VERSION_1_0; // fuck 1.0??

    VkInstanceCreateInfo        instance_info  = {
        .sType            = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &appinfo,
        .enabledLayerCount        = 0,
        .enabledExtensionCount    = n_required_exts,
        .ppEnabledExtensionNames  = required_exts,
    };

    //// when running with validation, we need reqire one more extension 
    //// and another layer 
    const char *tmp_exts[++n_required_exts];
    if (enable_validation) {
        dbg("size %lu \n", sizeof(required_exts));
        for (int i=0; i<n_required_exts-1; i++){
            tmp_exts[i] = required_exts[i];
        }
        tmp_exts[n_required_exts-1] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

        instance_info.enabledExtensionCount    = n_required_exts;
        instance_info.ppEnabledExtensionNames  = tmp_exts;

        const char *layers[1] = { "VK_LAYER_KHRONOS_validation" };
        instance_info.enabledLayerCount = arrlen(layers);
        instance_info.ppEnabledLayerNames = layers;

        /// this is to catch instance creation problems already before
        /// the instance is initialized. we will call make_debug_create_info
        /// again then
        VkDebugUtilsMessengerCreateInfoEXT debug_info;
        make_debug_create_info(&debug_info);
        instance_info.pNext = &debug_info;

//         //// fuck for the printf things
//         ///Populate the VkValidationFeaturesEXT
//         VkValidationFeaturesEXT validationFeatures = {};
//         validationFeatures.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
//         validationFeatures.enabledValidationFeatureCount = 1;
                
//         VkValidationFeatureEnableEXT enabledValidationFeatures[1] = {
//             VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT};
//         validationFeatures.pEnabledValidationFeatures = enabledValidationFeatures;
                
//         //// Then add the VkValidationFeaturesEXT to the VkInstanceCreateInfo
//         validationFeatures.pNext = instance_info.pNext;
//         instance_info.pNext = &validationFeatures;

    }
    else
        instance_info.enabledLayerCount = 0;

    exit_if( vkCreateInstance(&instance_info, NULL, ret) ) ;
}

/// fuck camel fuck c++ func, does it need to be a funcion anyways?
VkResult CreateDebugUtilsMessengerEXT( VkInstance instance,
                                       const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
                                       const VkAllocationCallbacks *pAllocator,
                                       VkDebugUtilsMessengerEXT *pDebugMessenger )
{
    PFN_vkCreateDebugUtilsMessengerEXT
    func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != NULL) {
        return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    } else {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

void init_debug_msgs(VkInstance instance, VkDebugUtilsMessengerEXT *messenger)
{
    VkDebugUtilsMessengerCreateInfoEXT debug_info;
    make_debug_create_info(&debug_info);

    exit_if( CreateDebugUtilsMessengerEXT(instance, &debug_info, NULL, & *messenger) );
}



/// fuck  we just select the first device that can do what we want.
/// in another order this might well be a software impl, so 
/// this code is just shit and we could just almost as well
/// take the first card that we find.
void select_physical_device( VkSurfaceKHR surface, 
                             VkInstance instance,
                             uint32_t *q_family_indices,
                             VkPresentModeKHR *present_mode,
                             VkPhysicalDevice *physical_device )
{
    dbg("select_physical_device\n");
    uint32_t n_devices = 0;
    vkEnumeratePhysicalDevices(instance, &n_devices, NULL);

    dbg("we found %u physical vulcan devices.\n", n_devices);

    if (n_devices == 0)
        err_exit("failed to find GPUs with Vulkan support!");

    VkPhysicalDevice devices[n_devices];
    vkEnumeratePhysicalDevices(instance, &n_devices, devices);

    for (int i = 0; i < n_devices; ++i) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);

        dbg(" checking device %d: %s:\n", i, props.deviceName);

        int good_queues = select_q_family_indices(devices[i], surface,
                                                   q_family_indices);
        dbg(" good_queues_ %d", good_queues);

        int good_exts = check_device_extensions(devices[i]);
        dbg(" good_exts %d\n", good_exts);

        /// we now know that we have swapchain support since we required it in 
        /// last step. now look for suitable swap chain properties

        // fuck consider moving that  to init_swap_chain?
        //  -> is it 1time only and is it relevant for device selection
        int good_present_mode = select_present_mode(devices[i], surface,
                                                     present_mode);
        dbg(" good_present_mode %d\n", good_present_mode);

        if (good_queues && good_exts && good_present_mode) {
            dbg(" using device %d\n", i);
            *physical_device = devices[i];
            break;
        }
    }

    if (*physical_device == NULL)
        err_exit("failed to find physical device");
}

void init_logical_device_and_queues( VkPhysicalDevice physical_device,
                                     const uint32_t q_family_indices[2],
                                     VkQueue *graphics_queue,
                                     VkQueue *presenting_queue,
                                     VkDevice *device )
{
    dbg("init_logical_device\n");
    /// we activate both graphics and present queue families on the logical 
    /// device these could be (and probably are) the same, in which case we 
    /// _must_ only activate the unique one.
    uint32_t n_qs = q_family_indices[graphics] != q_family_indices[presenting] ?
        2 : 1;
    VkDeviceQueueCreateInfo q_create_infos[n_qs];

    float queuePriority = 1.0;
    for (int i=0; i<n_qs; ++i) {
        VkDeviceQueueCreateInfo q_create_info = {};

        q_create_info.sType             = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q_create_info.queueFamilyIndex  = (i == 0) ?
              q_family_indices[graphics]
            : q_family_indices[presenting];
        q_create_info.queueCount        = 1;
        q_create_info.pQueuePriorities  = &queuePriority;

        q_create_infos[i] = q_create_info;
    }

    VkPhysicalDeviceFeatures device_features = {};

    VkDeviceCreateInfo device_create_info = {
        .sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount    = n_qs,
        .pQueueCreateInfos       = q_create_infos,
        .enabledExtensionCount   = arrlen(REQUIRED_DEVICE_EXTENSIONS),
        .ppEnabledExtensionNames = REQUIRED_DEVICE_EXTENSIONS,
        .pEnabledFeatures        = &device_features,
    };

    exit_if( vkCreateDevice(physical_device, &device_create_info, NULL, device) );

    vkGetDeviceQueue(*device, q_family_indices[graphics],   0, graphics_queue  );
    vkGetDeviceQueue(*device, q_family_indices[presenting], 0, presenting_queue);
}

