// glsl 330: keep only glowing pixels for bloom. 只保留發亮像素供 bloom。
in vec2 vUv;
uniform sampler2D uImage;
out vec4 fragColor;

void main() {
	vec3 color = texture(uImage, vUv).rgb;
	float peak = max(color.r, max(color.g, color.b));
	fragColor = vec4(color * smoothstep(1.15, 1.8, peak), 1.0);
}
