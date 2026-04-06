#version 330 core

layout(location = 0) in vec2 aPos;       // Destination position (output canvas pixels)
layout(location = 1) in vec2 aTexCoord;  // UV into source region (0-1)

uniform mat4 uProjection;               // Ortho projection matching output resolution

out vec2 vTexCoord;

void main()
{
    gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
    vTexCoord = aTexCoord;
}
