#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aOffset;
layout (location = 2) in vec2 aVel;

out vec2 pos;
out vec2 vel;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;


void main(){
    // vel = aVel;
    vel = vec2(0.0, 0.0);
    vec4 tempPos = projection * view * model * vec4(aOffset, 0.0, 1.0);
    pos = vec2(aOffset);
    gl_Position = tempPos + 0.001 * vec4(aPos, 0.0, 0.0);
}
