#include "globals.h"

#include <vulkan/vulkan.h>

/// fuck perhaps make a compilation unit

/// fuck do we need that function? is it one time use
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

    if (idx < 0)
        err_exit("find_memtype() .. failed");
    
    VkMemoryAllocateInfo alloc_info {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = requirements.size,
        .memoryTypeIndex = (uint32_t) idx,
    };

    /// fuck don't allocate memory for every single object
    exit_if( vkAllocateMemory(dev, &alloc_info, nullptr, buf_mem) );

    vkBindBufferMemory(dev, *buf, *buf_mem, 0);
}
