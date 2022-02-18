#ifndef VULKAN_UTIL_H
#define VULKAN_UTIL_H

#include "globals.h"

#include <vulkan/vulkan.h>

/// fuck perhaps make a compilation unit

/// fuck do we need that function? is it one time use
///// fuck is this like the one described there?
//// -> https://www.khronos.org/registry/vulkan/specs/1.3-extensions/man/html/VkPhysicalDeviceMemoryProperties.html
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

//// fuck this is shit! we don't need to decide every time on the right memory
//// types, do we?
void make_buf( VkPhysicalDevice pdev, VkDevice dev,
               VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
               uint32_t size,
               VkBuffer *buf,
               VkDeviceMemory *buf_mem )
{
    VkBufferCreateInfo buf_info {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    exit_if( vkCreateBuffer(dev, &buf_info, nullptr, buf) );

    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(dev, *buf, &requirements);

    /// fuck, this will only work with shared graphics memory
    int idx = find_memtype(pdev, requirements.memoryTypeBits, props);

    if (idx < 0) err_exit("find_memtype() .. failed");
    
    VkMemoryAllocateInfo alloc_info {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = requirements.size,
        .memoryTypeIndex = (uint32_t) idx,
    };

    /// fuck don't allocate memory for every single object
    exit_if( vkAllocateMemory(dev, &alloc_info, nullptr, buf_mem) );

    vkBindBufferMemory(dev, *buf, *buf_mem, 0);
}

inline int clamp(int d, int min, int max) {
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
    return { w, h };
}

#endif
