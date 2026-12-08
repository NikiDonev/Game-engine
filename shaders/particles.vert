#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aOffset;
layout (location = 2) in vec3 aColor;

out vec2 pos;
out vec3 color;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;


void main(){
    pos = aPos + aOffset; 
    color = aColor;

    gl_Position = projection * view * model * vec4(pos, 0.0, 1.0);
}
