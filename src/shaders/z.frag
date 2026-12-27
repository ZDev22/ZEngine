#version 460

layout(location = 0) in vec2 texCoord;
layout(location = 1) flat in uint texture;
layout(location = 2) flat in float opacity;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 1) uniform sampler2D texSampler[100];

void main() {
    vec4 color;
    switch(texture >> 16) {
    case 0:
        color = textureLod(texSampler[texture & 0xFFFFu], texCoord, 0.0);
        if (color.a == 0.0) discard;
        color.a *= opacity;
        break;
    case 1:
        color.r = .5;
        color.b = .5;
        color.g = .5;
        color.a = opacity;
        break;
    }
    outColor = color;
}
