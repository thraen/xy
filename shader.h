#ifndef SHADER_H
#define SHADER_H

#include <vulkan/vulkan.h>

VkShaderModule load_shader(
    VkDevice dev, 
    const char *fn
);

#endif //SHADER_H
