#version 330 core

out vec4 FragColor;
in vec2 pos;
in vec3 color;

void main(){
    vec2 Pos = normalize(pos);
    Pos = 1 - Pos / 2;
    FragColor = vec4(color, 1.0);
}
