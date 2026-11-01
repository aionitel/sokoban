#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;

uniform mat4 mvp;
uniform mat4 matModel;

out vec2 texCoord;
out vec3 groundPos;

void main()
{
    texCoord = vertexTexCoord;
    // Blade origin, snapped to the ground surface (tile tops are at y = 0).
    groundPos = vec3(matModel[3].x, 0.0, matModel[3].z);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
