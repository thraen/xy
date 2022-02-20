#ifndef LOAD_GLTF_H
#define LOAD_GLTF_H

#ifdef __cplusplus
extern "C" {
#endif

// load first mesh of a glb file of
// which we assume that indices are
// uint16_t, vertices are vec3 float
// etc
void
    //// fuck the name should be load_mesh or load_gltf
load_model( const char *fn,
            int   *n_vertices,
            char **vertices,
            char **normals, 
            char **uvs,
            int   *n_vertex_idxs,
            char **vertex_idxs,
            char **dat );

#ifdef __cplusplus
}
#endif

#endif
