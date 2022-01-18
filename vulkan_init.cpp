#include "globals.h"
#include "vulkan_init.h"

#include "string.h"

static const char* REQUIRED_EXTENSIONS[1] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

bool select_present_mode(VkPhysicalDevice device, VkSurfaceKHR surface, 
                         VkPresentModeKHR *ret)
{
    uint32_t n;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &n, nullptr);
    if (n == 0) return false;

    /// this one is guaranteed to be available, we may prefer another ... 
    *ret = VK_PRESENT_MODE_FIFO_KHR;

    /// fuck low latency but not so energy efficient
    VkPresentModeKHR prefered_mode = VK_PRESENT_MODE_MAILBOX_KHR;

    VkPresentModeKHR modes[n];
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &n, modes);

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

void init_instance( bool enable_validation, 
                    uint32_t n_required_exts, const char **required_exts,
                    VkInstance *ret )
{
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

    createinfo.enabledExtensionCount    = n_required_exts;
    createinfo.ppEnabledExtensionNames  = required_exts;
    createinfo.enabledLayerCount        = 0;

    if (enable_validation) {
        // do we crash if the validation layers aren't supported by platform?
        const char *layers[1] = { "VK_LAYER_KHRONOS_validation" };
        createinfo.enabledLayerCount = arrlen(layers);
        createinfo.ppEnabledLayerNames = layers;
    }
    else
        createinfo.enabledLayerCount = 0;

    exit_if( vkCreateInstance(&createinfo, nullptr, ret) ) ;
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
    vkEnumeratePhysicalDevices(instance, &n_devices, nullptr);

    dbg("we found %u physical vulcan devices.\n", n_devices);

    if (n_devices == 0)
        err_exit("failed to find GPUs with Vulkan support!");

    VkPhysicalDevice devices[n_devices];
    vkEnumeratePhysicalDevices(instance, &n_devices, devices);

    for (int i = 0; i < n_devices; ++i) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);

        dbg(" checking device %d: %s:\n", i, props.deviceName);

        bool good_queues = select_q_family_indices(devices[i], surface,
                                                   q_family_indices);
        dbg(" good_queues_ %d", good_queues);

        bool good_exts = check_device_extensions(devices[i]);
        dbg(" good_exts %d\n", good_exts);

        /// we now know that we have swapchain support since we required it in 
        /// last step. now look for suitable swap chain properties

        // fuck consider moving that  to init_swap_chain?
        //  -> is it 1time only and is it relevant for device selection
        bool good_present_mode = select_present_mode(devices[i], surface,
                                                     present_mode);
        dbg(" good_present_mode %d\n", good_present_mode);

        if (good_queues && good_exts && good_present_mode) {
            dbg(" using device %d\n", i);
            *physical_device = devices[i];
            break;
        }
    }

    if (*physical_device == nullptr)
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
        VkDeviceQueueCreateInfo q_create_info {};

        q_create_info.sType             = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q_create_info.queueFamilyIndex  = (i == 0) ?
              q_family_indices[graphics]
            : q_family_indices[presenting];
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

    exit_if( vkCreateDevice(physical_device, &device_create_info, nullptr, device) );

    vkGetDeviceQueue(*device, q_family_indices[graphics],   0, graphics_queue  );
    vkGetDeviceQueue(*device, q_family_indices[presenting], 0, presenting_queue);
}

