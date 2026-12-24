#version 330 core

out vec4 FragColor;
in vec2 pos;
in vec3 color;


     vec3 colorRamp(float t) {                                                                                                                              
         t = clamp(t, 0.0, 1.0);                                                                                                                            
         // cosine palette (smooth, rainbow-like); tweak phase vec3 to shift colors                                                                         
         return 0.5 + 0.5 * cos(6.28318530718 * (t + vec3(0.0, 0.33, 0.67)));                                                                               
     }                                                                                                                                                      
void main(){
    vec2 Pos = normalize(pos);
    Pos = 1 - Pos / 2;
    float t = length(color) / 100.0f;
    float x = color.x, y = color.y;
    float angle = atan(y/x);
    vec3 col = colorRamp(abs(angle));
    FragColor = vec4(col, 1.0);
}
