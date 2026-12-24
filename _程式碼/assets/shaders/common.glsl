// glsl 330: shared uniforms, sky colour and toon lighting (prepended to every shader).
// 共用 uniform、天空顏色與卡通光照（會接在每個 shader 前面）。
uniform vec3 uSunDirection;
uniform vec3 uCameraPos;
uniform float uTime;
// 0 cartoon, 1 realistic, 2 ASCII, 3 pencil. 0 卡通、1 寫實、2 ASCII、3 鉛筆。
uniform int uStyle;

// Dusk sky: orange horizon to violet zenith, with sun and flat cartoon clouds.
// 暮光天空：橘色地平線到紫色天頂，含太陽與平塗卡通雲。
vec3 skyColor(vec3 direction) {
	float height = max(direction.y, 0.0);
	vec3 color = mix(vec3(1.00, 0.55, 0.35), vec3(0.86, 0.36, 0.52), smoothstep(0.02, 0.18, height));
	color = mix(color, vec3(0.30, 0.22, 0.52), smoothstep(0.14, 0.42, height));
	color = mix(color, vec3(0.08, 0.09, 0.28), smoothstep(0.38, 0.85, height));

	float sunAmount = dot(direction, uSunDirection);
	color += vec3(1.0, 0.45, 0.20) * pow(max(sunAmount, 0.0), 24.0) * 0.55;
	color = mix(color, vec3(2.4, 1.7, 0.9), smoothstep(0.9975, 0.9981, sunAmount));

	float angle = atan(direction.z, direction.x);
	float wave = sin(angle * 5.0 + uTime * 0.02) + sin(angle * 11.0 - uTime * 0.015) * 0.6;
	float band = sin(height * 46.0 + wave * 1.7);
	float cloud = smoothstep(0.55, 0.62, band + wave * 0.22)
		* smoothstep(0.04, 0.09, height) * (1.0 - smoothstep(0.24, 0.34, height));
	vec3 cloudColor = mix(vec3(1.0, 0.68, 0.52), vec3(0.62, 0.36, 0.62), smoothstep(0.08, 0.26, height));
	if (uStyle == 1) {
		// Soft, blurred streaks instead of flat cartoon shapes.
		// 寫實風格用柔和雲帶取代平塗形狀。
		cloud = smoothstep(-0.4, 1.6, band + wave) * smoothstep(0.03, 0.10, height)
			* (1.0 - smoothstep(0.16, 0.45, height)) * 0.55;
	}
	color = mix(color, cloudColor, cloud * 0.85);

	vec2 cell = floor(vec2(angle * 90.0, height * 130.0));
	float seed = fract(sin(dot(cell, vec2(12.9898, 78.233))) * 43758.5453);
	float twinkle = 0.6 + 0.4 * sin(uTime * 2.0 + seed * 40.0);
	vec2 inside = fract(vec2(angle * 90.0, height * 130.0)) - 0.5;
	float dot_shape = 1.0 - smoothstep(0.10, 0.24, length(inside));
	color += vec3(step(0.993, seed) * dot_shape * smoothstep(0.3, 0.6, height) * twinkle);
	return color;
}

// Fade far surfaces into the horizon colour.
// 讓遠處表面融入地平線顏色。
vec3 applyFog(vec3 color, vec3 worldPos) {
	vec3 toPoint = worldPos - uCameraPos;
	float amount = 1.0 - exp(-max(length(toPoint.xz) - 130.0, 0.0) * 0.0050);
	vec3 horizon = skyColor(normalize(vec3(toPoint.x, 3.0, toPoint.z)));
	return mix(color, horizon, clamp(amount, 0.0, 0.85));
}
