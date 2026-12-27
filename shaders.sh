# run this file when you make modifications to the shaders to re-compile them
# make sure to run 'chmod +x shaders.sh' to run this file

mkdir -p bin/shaders
glslc -O --target-env=vulkan1.2 src/shaders/z.frag -o bin/shaders/z.frag.spv
glslc -O --target-env=vulkan1.2 src/shaders/z.vert -o bin/shaders/z.vert.spv
