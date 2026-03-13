#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUV;

uniform mat4 viewProjection;
uniform mat4 model;

out vec2 TextureCord;

void main() 
{
    gl_Position = viewProjection * model * vec4(aPos, 1.0);
    TextureCord = aUV;
}