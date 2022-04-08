#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <vulkan/vulkan.h>

VkShaderModule load_shader(
    VkDevice dev, 
    const char *fn
);

#ifdef __cplusplus
}
#endif
