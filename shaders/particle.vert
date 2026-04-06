#version 330 core
layout(location = 0) in vec2 aCorner;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in vec3 aInstancePos;
layout(location = 3) in float aInstanceSize;
layout(location = 4) in vec4 aInstanceColor;

uniform mat4 uView;
uniform mat4 uProjection;
uniform vec3 uCamRight;
uniform vec3 uCamUp;
uniform bool uUseInstancing;
uniform vec3 uSinglePos;
uniform float uSingleSize;
uniform vec4 uSingleColor;

out vec2 vTexCoord;
out vec4 vColor;

void main() {
    vec3 center = uUseInstancing ? aInstancePos : uSinglePos;
    float size = uUseInstancing ? aInstanceSize : uSingleSize;
    vec4 color = uUseInstancing ? aInstanceColor : uSingleColor;

    vec3 worldPos = center + (aCorner.x * uCamRight + aCorner.y * uCamUp) * size;
    gl_Position = uProjection * uView * vec4(worldPos, 1.0);
    vTexCoord = aTexCoord;
    vColor = color;
}
