#version 330 core

out vec4 FragColor;
in vec2 pos;

void main(){
    vec2 normPos = normalize(pos);
    FragColor = vec4(pos, 1.0f, 1.0f);
}
