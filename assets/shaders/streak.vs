#version 330
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 fragPos;
out vec3 normal;
out vec2 texCoord;
out float digit;

uniform mat4 view;
uniform mat4 projection;
uniform int scoreDigits[8];

void main() {
    digit = float(scoreDigits[gl_InstanceID]);

    mat4 model = mat4(0.75);
    model[3][0] = -18.5*float(gl_InstanceID) + 1150.0;
    model[3][1] = 150.0;
    model[3][3] = 1.0;

    gl_Position = projection * view * model * vec4(aPos, 1.0f);
    fragPos = vec3(model * vec4(aPos, 1.0));
    normal = mat3(transpose(inverse(model))) * aNormal;
    texCoord = aTexCoord;
}