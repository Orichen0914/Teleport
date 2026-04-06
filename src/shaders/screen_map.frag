#version 330 core

in vec2 vTexCoord;

uniform sampler2D uSpoutTexture;
uniform vec4 uSourceRect;  // (x, y, w, h) normalized on full Spout texture

out vec4 FragColor;

void main()
{
    // Map the 0-1 UV into the actual source region on the Spout texture
    vec2 texCoord = uSourceRect.xy + vTexCoord * uSourceRect.zw;
    texCoord.y = 1.0 - texCoord.y;
    FragColor = texture(uSpoutTexture, texCoord);
}
