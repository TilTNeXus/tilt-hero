#version 330
precision mediump float;

in vec3 fragPos;
in vec2 texCoord;

out vec4 fragColor;

uniform sampler2D tex;
uniform vec3 viewPos;

void main() {
    float maxDistance = 2.5;
    float dist = distance(fragPos.yz, viewPos.yz);
    float highwayAlpha = clamp(5.0 * (maxDistance - dist), 0.0, 1.0);
    fragColor = texture(tex, texCoord);
    fragColor.a *= highwayAlpha;
}