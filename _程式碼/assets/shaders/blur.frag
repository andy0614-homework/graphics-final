// glsl 330: one direction of a Gaussian blur. 單一方向的高斯模糊。
in vec2 vUv;
uniform sampler2D uImage;
uniform vec2 uStep;
out vec4 fragColor;

void main() {
	float weights[5] = float[](0.227, 0.195, 0.122, 0.054, 0.016);
	vec3 color = texture(uImage, vUv).rgb * weights[0];
	for (int i = 1; i < 5; ++i) {
		color += texture(uImage, vUv + uStep * float(i)).rgb * weights[i];
		color += texture(uImage, vUv - uStep * float(i)).rgb * weights[i];
	}
	fragColor = vec4(color, 1.0);
}
