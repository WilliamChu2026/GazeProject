#version 330 core

in vec2 TextureCord;
out vec4 FragColor;

uniform vec4 uColor;
uniform sampler2D uTexture;

void main() 
{
    FragColor = texture(uTexture, TextureCord) * uColor;
}