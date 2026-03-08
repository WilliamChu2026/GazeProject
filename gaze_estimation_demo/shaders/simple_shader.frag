#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
uniform sampler2D textureSampler;

void main() {
    // 採樣 Texture 顏色並輸出
    
    FragColor = texture(textureSampler, TexCoord);
}