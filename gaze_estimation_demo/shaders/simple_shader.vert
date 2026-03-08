#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

uniform mat4 projection;
uniform mat4 view;
uniform float pointSize;

out vec2 TexCoord;

void main() {
    gl_Position = projection * view * vec4(aPos, 1.0);
    gl_PointSize = pointSize; // 可以在這裡動態控制點的大小
    TexCoord = aTexCoord;
}