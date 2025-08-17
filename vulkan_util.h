#ifndef VULKAN_UTIL_H
#define VULKAN_UTIL_H

#include "globals.h"

#include <vulkan/vulkan.h>

uint32_t find_memtype( VkPhysicalDevice pdev, uint32_t type_flags,
                       VkMemoryPropertyFlags flags )
{
    VkPhysicalDeviceMemoryProperties properties;
    vkGetPhysicalDeviceMemoryProperties(pdev, &properties);

    for (uint32_t i = 0; i < properties.memoryTypeCount; ++i) {
        if (    (type_flags & (1 << i))
             && (properties.memoryTypes[i].propertyFlags & flags) == flags )
            return i;
    }
    return -1;
}

void make_buf( VkPhysicalDevice pdev, VkDevice dev,
               VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
               uint32_t size,
               VkBuffer *buf,
               VkDeviceMemory *buf_mem )
{
    VkBufferCreateInfo buf_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    exit_if( vkCreateBuffer(dev, &buf_info, NULL, buf) );

    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(dev, *buf, &requirements);

    //// xxx do we have to decide every time what the right memory
    /// ! fuck, this will only work with shared graphics memory !
    int idx = find_memtype(pdev, requirements.memoryTypeBits, props);

    if (idx < 0) err_exit("find_memtype() .. failed");
    
    VkMemoryAllocateInfo alloc_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = requirements.size,
        .memoryTypeIndex = (uint32_t) idx,
    };

    exit_if( vkAllocateMemory(dev, &alloc_info, NULL, buf_mem) );

    vkBindBufferMemory(dev, *buf, *buf_mem, 0);
}

static inline
int clamp(int d, int min, int max) {
  const double t = d < min ? min : d;
  return t > max ? max : t;
}

VkExtent2D clamp_extent(VkSurfaceCapabilitiesKHR cap, float realw, float realh)
{
    /// extent is the resolution of the swap chain images

    /// if vulkan's notion of width and height differs from what the 
    /// window manager thinks or so
    if (cap.currentExtent.width != UINT32_MAX)
        return cap.currentExtent;

    uint32_t w = clamp((uint32_t) realw,
                       cap.minImageExtent.width,  cap.maxImageExtent.width);
    uint32_t h = clamp((uint32_t) realh,
                       cap.minImageExtent.height, cap.maxImageExtent.height);
    return (VkExtent2D) { w, h };
}

#endif
