#version 330
precision mediump float;

in vec2 texCoord;
in float digit;

out vec4 fragColor;

uniform sampler2D tex;

vec4 hueShift(vec4 color, float hue) {
    const vec3 k = vec3(0.57735, 0.57735, 0.57735);
    float cosAngle = cos(hue);
    return vec4(color.rgb * cosAngle + cross(k, color.rgb) * sin(hue) + k * dot(k, color.rgb) * (1.0 - cosAngle), color.a);
}

void main() {
    fragColor = hueShift(texture(tex, texCoord + vec2(digit/11.0, 0.0)), -2.3);
}