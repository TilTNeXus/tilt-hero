/*
#version 330
precision mediump float;

in vec3 fragPos;
in vec2 texCoord;
in vec3 normal;
in vec2 noteValue;
in float toDiscard;

out vec4 fragColor;

uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform float ticks;

uniform sampler2D tex;

vec4 hueShift(vec4 color, float hue) {
    const vec3 k = vec3(0.57735, 0.57735, 0.57735);
    float cosAngle = cos(hue);
    return vec4(color.rgb * cosAngle + cross(k, color.rgb) * sin(hue) + k * dot(k, color.rgb) * (1.0 - cosAngle), color.a);
}

void main() {

    if (fragPos.y < 0.0) discard;
    if (toDiscard == 1.0) discard;
    
    float maxDistance = 2.0;
    float dist = distance(fragPos.yz, viewPos.yz);
    float noteAlpha = clamp(5.0 * (maxDistance - dist), 0.0, 1.0);
    float timePassed = float(ticks/1000000000);
    float noteRotation = clamp(timePassed, 0.0, 1.0);

    // grybo hue angle in radians
    float noteHues[5] = float[5](2.0, 0.0, 0.9, 4.0, 0.5);
    int note = int(noteValue.x);

    float ambientStrength = 0.6;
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

    vec4 texColor;
    vec4 hueShiftedTexColor = hueShift(texture(tex, texCoord + vec2(0.0, timePassed)), noteHues[note]);
    if (texCoord.x > 0.75 || 0.5 > texCoord.x) {
        texColor = hueShiftedTexColor;
    } else {
        texColor = texture(tex, texCoord);
    }
    if (noteValue.y == 1) {
        if (fragPos.y > 0.03) texColor.rgb = vec3(0.8);
    }
    if (noteValue.y == 2 && 0.015 < fragPos.y && fragPos.y < 0.033) noteAlpha *= 0.3;
    vec3 result = (ambient + diffuse + specular) * texColor.rgb;
    fragColor = vec4(result, texColor.a * noteAlpha);
}
*/
#version 330
precision mediump float;

in vec3 fragPos;
in vec2 texCoord;
in vec3 normal;
in float instance;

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

    float noteHues[5] = float[5](2.0, 0.0, 0.9, 4.0, 0.5);

    float ambientStrength = 0.3;
    vec3 ambient = ambientStrength * lightColor;

    vec3 norm = normalize(normal);
    vec3 lightDir = normalize(lightPos - fragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = 0.9 * diff * lightColor;

    float specularStrength = 0.0;
    vec3 viewDir = normalize(viewPos - fragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 2.0);
    vec3 specular = specularStrength * spec * lightColor;  

    vec4 texColor = hueShift(texture(tex, texCoord), noteHues[int(instance)]);

    vec3 result = (ambient + diffuse + specular) * texColor.rgb;
    fragColor = vec4(result, texColor.a);
}