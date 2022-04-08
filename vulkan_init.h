#pragma once

#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {graphics, presenting};

int select_present_mode(VkPhysicalDevice device, VkSurfaceKHR surface, 
                        VkPresentModeKHR *ret);

int select_q_family_indices(VkPhysicalDevice device, VkSurfaceKHR surface,
                            uint32_t* indices);

int check_device_extensions(VkPhysicalDevice device);

void init_instance( int enable_validation, 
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

#ifdef __cplusplus
}
#endif
