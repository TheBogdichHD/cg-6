#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec4 aColor;

uniform mat4 uView;
uniform mat4 uProjection;
uniform float uPointSize;

out vec4 vColor;

void main() {
    vColor = aColor;
    vec4 viewPos = uView * vec4(aPosition, 1.0);
    gl_Position = uProjection * viewPos;

    // Spark size now attenuates with distance: farther sparks look smaller.
    float distanceToCamera = max(0.001, -viewPos.z);
    gl_PointSize = clamp(uPointSize / distanceToCamera, 10.0, uPointSize);
}
