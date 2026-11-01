#version 330

in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
in vec4 vertexColor;

uniform mat4 mvp;
uniform mat4 matModel;

out vec3 normal;
out vec3 worldPos;
out vec2 texCoord;
out vec4 color;

void main() {
    worldPos = vec3(matModel * vec4(vertexPosition, 1.0));
    normal = normalize(mat3(matModel) * vertexNormal);

    texCoord = vertexTexCoord;
    color = vertexColor;

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
