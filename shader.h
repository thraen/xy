#pragma once

#include <vulkan/vulkan.h>

VkShaderModule load_shader(
    VkDevice dev, 
    const char *fn
);
