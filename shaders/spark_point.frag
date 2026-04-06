#version 330 core
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uSparkTex;

void main() {
    vec4 spark = texture(uSparkTex, gl_PointCoord);
    float alpha = spark.a * vColor.a;
    if(alpha <= 0.001) {
        discard;
    }
    FragColor = vec4(vColor.rgb, alpha);
}
