
#version 330 core

in vec2 texCoord;

out vec4 FragColor;

uniform sampler2D blockTexture;

uniform bool useOverrideColor;
uniform vec4 overrideColor;

void main() {
    if (useOverrideColor) {
        FragColor = overrideColor;
        return;
    }

    vec4 color = texture(blockTexture, texCoord);

    if (color.a < 0.1)
        discard;

    FragColor = color;
}
