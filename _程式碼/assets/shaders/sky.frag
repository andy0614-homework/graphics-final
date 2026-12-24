// glsl 330: sky behind everything. 天空背景。
in vec2 vUv;
uniform mat4 uInverseViewProjection;
out vec4 fragColor;

void main() {
	vec4 far = uInverseViewProjection * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
	fragColor = vec4(skyColor(normalize(far.xyz / far.w - uCameraPos)), 1.0);
}
