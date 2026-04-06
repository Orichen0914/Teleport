#version 330 core

in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform bool uFlipY;  // true for Spout input, false for compositor output

out vec4 FragColor;

void main()
{
    vec2 tc = vTexCoord;
    if (uFlipY) {
        tc.y = 1.0 - tc.y;
    }
    FragColor = texture(uTexture, tc);
}
