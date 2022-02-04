#ifdef LOAD_GLTF_H
#define LOAD_GLTF_H

#ifdef __cplusplus
extern "C" {
#endif

// load first mesh of a glb file of
// which we assume that indices are
// uint16_t, vertices are vec3 float
// etc
void
load_model( const char *fn,
            char **vertex_offset,
            char **vertex_idx_offset,
            char **dat );

#ifdef __cplusplus
}
#endif

#endif
