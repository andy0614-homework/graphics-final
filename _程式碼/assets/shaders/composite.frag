// glsl 330: ink outline, bloom and vignette. 墨線描邊、bloom 與暗角。
in vec2 vUv;
uniform sampler2D uImage;
uniform sampler2D uBloom;
uniform sampler2D uDepth;
uniform vec2 uTexel;
uniform float uNear;
uniform float uFar;
out vec4 fragColor;

// Depth buffer value to view distance. 深度值換成視距。
float viewDistance(vec2 uv) {
	float depth = texture(uDepth, uv).r;
	return 2.0 * uNear * uFar / (uFar + uNear - (depth * 2.0 - 1.0) * (uFar - uNear));
}

void main() {
	vec3 color = texture(uImage, vUv).rgb;

	// A jump in the second derivative of depth marks a silhouette.
	// 深度二階差的突變代表輪廓。
	float center = viewDistance(vUv);
	float edge = abs(viewDistance(vUv + vec2(uTexel.x, 0.0)) + viewDistance(vUv - vec2(uTexel.x, 0.0)) - 2.0 * center)
		+ abs(viewDistance(vUv + vec2(0.0, uTexel.y)) + viewDistance(vUv - vec2(0.0, uTexel.y)) - 2.0 * center);
	float ink = smoothstep(0.05, 0.10, edge / center) * (1.0 - smoothstep(90.0, 220.0, center));
	color = mix(color, vec3(0.10, 0.06, 0.18), ink * 0.85);

	color += texture(uBloom, vUv).rgb * 0.85;
	vec2 fromCenter = vUv - 0.5;
	color *= 1.0 - dot(fromCenter, fromCenter) * 0.45;

	// Soft shoulder so bright areas do not clip harshly.
	// 柔和壓縮高光，避免死白。
	vec3 over = max(color - 0.8, 0.0);
	color = min(color, 0.8) + 0.2 * (1.0 - exp(-over * 3.0));
	fragColor = vec4(color, 1.0);
}
