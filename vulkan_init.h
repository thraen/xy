#ifndef VULKAN_INIT_H
#define VULKAN_INIT_H

#include <vulkan/vulkan.h>

enum {graphics, presenting};

bool select_present_mode(VkPhysicalDevice device, VkSurfaceKHR surface, 
                         VkPresentModeKHR *ret);

bool select_q_family_indices(VkPhysicalDevice device, VkSurfaceKHR surface,
                             uint32_t* indices);

bool check_device_extensions(VkPhysicalDevice device);

void init_instance( bool enable_validation, 
                    uint32_t n_required_exts, const char **required_exts,
                    VkInstance *ret );

void init_debug_msgs( VkInstance instance,
                           VkDebugUtilsMessengerEXT *messenger );

void select_physical_device( VkSurfaceKHR surface,
                             VkInstance instance,
                             uint32_t *q_family_indices,
                             VkPresentModeKHR *present_mode,
                             VkPhysicalDevice *physical_device );


void init_logical_device_and_queues( VkPhysicalDevice physical_device,
                                     const uint32_t q_family_indices[2],
                                     VkQueue *graphics_queue,
                                     VkQueue *presenting_queue,
                                     VkDevice *device );

#endif
