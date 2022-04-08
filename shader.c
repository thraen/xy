#include "globals.h"
#include "shader.h"

#include <stdio.h> // FILE etc in read_file 
#include <stdlib.h>

void read_file(const char *fn, size_t *sze, char **ret) {
    FILE *f     = fopen(fn, "rb");

    fseek(f, 0, SEEK_END);
    *sze = ftell(f);
    fseek(f, 0, SEEK_SET);

    *ret = (char*) malloc( (*sze)* sizeof(*ret) );

    dbg("reading %lu byte from %s\n", *sze, fn);
    if ( *sze != fread(*ret, sizeof(char), *sze, f) )
        err_exit("error reading file %s\n", fn);

    fclose(f);
}

VkShaderModule load_shader(VkDevice dev, const char *fn) {
    dbg("loading shader %s\n", fn);
    size_t size;
    char* code;
    read_file(fn, &size, &code);

    VkShaderModule module;

    VkShaderModuleCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .codeSize = size,
        .pCode = (uint32_t*)code,
    };

    vkCreateShaderModule(dev, &create_info, NULL, &module);
    free(code);

    return module;
}

