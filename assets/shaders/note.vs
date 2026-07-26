#version 330
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 fragPos;
out vec3 normal;
out vec2 texCoord;
out vec2 noteValue;
out float toDiscard;
out float sustaining;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform ivec2 notes[64];
uniform vec2 offsets[64];

void main() {
    noteValue = vec2(notes[gl_InstanceID]);
    float start = offsets[gl_InstanceID].x;
    float end = offsets[gl_InstanceID].y;
    float length = end - start;
    sustaining = 0.0;
    if (start < 0.3 && length > 0.0) sustaining = 1.0;

    toDiscard = 0.0;
    if (start == 0.0) toDiscard = 1.0;

    mat4 noteModel = mat4(1.0);
    noteModel[3][0] = 0.15*noteValue.x - 0.3;
    noteModel[3][2] = -start;
    mat4 susModel = noteModel;
    susModel[2][2] = length;
    susModel[3][1] = 0.11;

    noteModel = model * noteModel;
    susModel = model * susModel;

    if (aPos.y >= 0.0 || length == 0.0) {
        gl_Position = projection * view * noteModel * vec4(aPos, 1.0f);
        fragPos = vec3(noteModel * vec4(aPos, 1.0));
        normal = mat3(transpose(inverse(noteModel))) * aNormal;
    } else {
        gl_Position = projection * view * susModel * vec4(aPos, 1.0f);
        fragPos = vec3(susModel * vec4(aPos, 1.0));
        normal = mat3(transpose(inverse(susModel))) * aNormal;
    }
    texCoord = aTexCoord;
}