#version 330
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 fragPos;
out vec3 normal;
out vec2 texCoord;
out float instance;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform int buttonStates[5];

void main() {

    instance = float(gl_InstanceID);
    mat4 noteModel = mat4(1.0);
    noteModel[3][0] = 0.15*float(gl_InstanceID) - 0.3;
    noteModel[3][2] = -0.5625;
    if (buttonStates[gl_InstanceID] == 0) {
        noteModel[0][0] = -1.0;
        noteModel[1][1] = -1.0;
    }
    noteModel = model * noteModel;

    gl_Position = projection * view * noteModel * vec4(aPos, 1.0f);
    fragPos = vec3(noteModel * vec4(aPos, 1.0));
    normal = mat3(transpose(inverse(noteModel))) * aNormal;
    texCoord = aTexCoord;
}