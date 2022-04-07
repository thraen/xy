#!/usr/bin/env python3
from pygltflib import GLTF2
import pathlib
import struct

import miniball
import numpy as np


gltf = GLTF2()
# filename = "models/0_tetraeder.glb"
filename = "models/2_cube.glb"
gltf = GLTF2().load(filename)

binary_blob = gltf.binary_blob()

# get the first mesh in the current scene (in this example there is only one scene and one mesh)
mesh = gltf.meshes[gltf.scenes[gltf.scene].nodes[0]]

### this is a shit way of getting the data
# for primitive in mesh.primitives:
##et the binary data for this mesh primitive from the buffer
#     v_accessor = gltf.accessors[primitive.attributes.POSITION]
#     bufferView = gltf.bufferViews[v_accessor.bufferView]
#     buffer = gltf.buffers[bufferView.buffer]
#     data = gltf.get_data_from_buffer_uri(buffer.uri)
##pull each vertex from the binary buffer and convert it into a tuple of python floats
#     vertices = []
#     for i in range(v_accessor.count):
#         index = bufferView.byteOffset + v_accessor.byteOffset + i*12  # the location in the buffer of this vertex
#         d = data[index:index+12]  # the vertex data
#         v = struct.unpack("<fff", d)   # convert from base64 to three floats
#         vs.append(v)
#         print(i, v)
#     print(primitive.indices)
# S = np.array(vertices)

for primitive in mesh.primitives:
    ### better way of getting points from data
    v_accessor = gltf.accessors[gltf.meshes[0].primitives[0].attributes.POSITION]
    v_buffer_view = gltf.bufferViews[v_accessor.bufferView]
    vertices = np.frombuffer(
        binary_blob[
              v_buffer_view.byteOffset
            + v_accessor.byteOffset : v_buffer_view.byteOffset
            + v_buffer_view.byteLength
        ],
        dtype="float32",
        count=v_accessor.count * 3, #### because it's vec3!
    ).reshape((-1, 3))
    print(vertices)

    vi_accessor = gltf.accessors[gltf.meshes[0].primitives[0].indices]
    vi_buffer_view = gltf.bufferViews[vi_accessor.bufferView]
    vertex_indices = np.frombuffer(
        binary_blob[
              vi_buffer_view.byteOffset
            + vi_accessor.byteOffset : vi_buffer_view.byteOffset
            + vi_buffer_view.byteLength
        ],
        dtype="ushort",
        count=vi_accessor.count,
    ).reshape((-1, 3))
    print(vertex_indices)

# convert a numpy array for some manipulation

# use a third party library to perform Ritter's algorithm for finding smallest bounding sphere
C, radius_squared = miniball.get_bounding_ball(vertices)

# output the results
print(f"center of bounding sphere: {C}\nradius squared of bounding sphere: {radius_squared}")

