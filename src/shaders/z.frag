#version 460
#extension GL_EXT_nonuniform_qualifier : require

layout(location = 0) in vec2 texCoord;
layout(location = 1) flat in uint texIndex;
layout(location = 2) flat in uint texShader;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 1) uniform sampler2D texSampler[];

void main() {
    vec4 color;
    switch(texShader) {
    case 0:
        color = textureLod(texSampler[nonuniformEXT(texIndex)], texCoord, 0.0);
        if (color.a == 0.0) discard;
        break;
    case 1:
        color.r = .5;
        color.b = .5;
        color.g = .5;
        break;
    }
    outColor = color;
}
