#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;
layout(location = 2) in vec2 aUV;

out vec2 texCoord;

uniform mat4 view;
uniform mat4 projection;
uniform vec3 chunkOffset;

void main() {
    texCoord = aUV;

    vec3 position = aPos + chunkOffset;

    gl_Position = projection * view * vec4(position, 1.0);
}