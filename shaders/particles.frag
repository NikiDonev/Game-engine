#version 330 core

out vec4 FragColor;
in vec2 pos;
in vec2 vel;

uniform float time;

vec3 colorRamp(float t) { 
    t = clamp(t, 0.0, 1.0);
    return 0.5 + 0.5 * cos(6.28318530718 * (t + vec3(0.0, 0.33, 0.67)));
}

vec3 rgb2hsv(vec3 c) {
    vec4 K = vec4(0.0, -1.0 / 3.0, 2.0 / 3.0, -1.0);
    vec4 p = mix(vec4(c.bg, K.wz), vec4(c.gb, K.xy), step(c.b, c.g));
    vec4 q = mix(vec4(p.xyw, c.r), vec4(c.r, p.yzx), step(p.x, c.r));

    float d = q.x - min(q.w, q.y);
    float e = 1.0e-10;
    return vec3(abs(q.z + (q.w - q.y) / (6.0 * d + e)), d / (q.x + e), q.x);
}

vec3 hsv2rgb(vec3 c)
{
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}
vec3 colorDist(float t){
    vec3 color = hsv2rgb(vec3(sin(t * 5.0f), 1.0, 1.0));
    return color;
}

void main(){
    float dist = length(pos);
    vec3 hsv = vec3(dist, 1.0, 1.0);
    vec3 rgb = hsv2rgb(hsv);
    vec3 color = hsv2rgb(vec3(sin(dist / 400.0), 1.0, 1.0));
    FragColor = vec4(color, 1.0);
    // return;
    float angle = atan(pos.y, pos.x);
    // FragColor = vec4(colorDist(angle), 1.0);
    // FragColor = vec4(0.0, 0.0, 1.0, 1.0);
}
