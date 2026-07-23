#version 330
precision mediump float;

in vec3 fragPos;
in vec2 texCoord;
in vec3 normal;
in float digit;

out vec4 fragColor;

uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewPos;

uniform sampler2D tex;

vec4 hueShift(vec4 color, float hue) {
    const vec3 k = vec3(0.57735, 0.57735, 0.57735);
    float cosAngle = cos(hue);
    return vec4(color.rgb * cosAngle + cross(k, color.rgb) * sin(hue) + k * dot(k, color.rgb) * (1.0 - cosAngle), color.a);
}

void main() {

    float ambientStrength = 1.0;
    vec3 ambient = ambientStrength * lightColor;

    vec3 norm = normalize(normal);
    vec3 lightDir = normalize(lightPos - fragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = 0.5 * diff * lightColor;

    float specularStrength = 0.7;
    vec3 viewDir = normalize(viewPos - fragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 8.0);
    vec3 specular = specularStrength * spec * lightColor;  

    vec4 texColor = hueShift(texture(tex, texCoord + vec2(digit/11.0, 0.0)), -2.3);
    vec3 result = (ambient + diffuse + specular) * texColor.rgb;
    fragColor = vec4(result, texColor.a);
}