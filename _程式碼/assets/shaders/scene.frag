// glsl 330: cel shading, or smooth lighting with shadows in the realistic style.
// 色階著色；寫實風格改用平滑光照與陰影。
in vec3 vWorld;
in vec3 vNormal;
in vec4 vColor;
uniform float uOpacity;
uniform sampler2D uShadowMap;
uniform mat4 uLightViewProjection;
out vec4 fragColor;

// Three flat bands with a rim light. 三段平塗色階加邊緣光。
vec3 cartoonLight(vec3 normal, vec3 view) {
	float light = dot(normal, uSunDirection);
	vec3 shade = vec3(0.34, 0.30, 0.55);
	shade = mix(shade, vec3(0.70, 0.52, 0.62), smoothstep(-0.02, 0.02, light));
	shade = mix(shade, vec3(1.18, 0.92, 0.72), smoothstep(0.48, 0.52, light));
	vec3 color = vColor.rgb * shade;

	float rim = smoothstep(0.62, 0.68, 1.0 - max(dot(normal, view), 0.0));
	return color + vec3(1.0, 0.55, 0.35) * rim * smoothstep(-0.4, 0.3, light) * 0.35;
}

// Fraction of sunlight that reaches the point (soft edge).
// 陽光照到該點的比例（柔和邊緣）。
float sunVisibility(vec3 normal, vec3 toSun) {
	vec4 clip = uLightViewProjection * vec4(vWorld + normal * 0.25, 1.0);
	vec3 spot = clip.xyz / clip.w * 0.5 + 0.5;
	if (spot.x < 0.0 || spot.x > 1.0 || spot.y < 0.0 || spot.y > 1.0 || spot.z > 1.0) {
		return 1.0;
	}
	float bias = 0.0008 + 0.002 * (1.0 - max(dot(normal, toSun), 0.0));
	vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
	float lit = 0.0;
	for (int x = -2; x <= 2; ++x) {
		for (int y = -2; y <= 2; ++y) {
			float blocker = texture(uShadowMap, spot.xy + vec2(x, y) * texel).r;
			lit += step(spot.z - bias, blocker);
		}
	}
	return lit / 25.0;
}

float hash(vec3 p) {
	return fract(sin(dot(p, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

// Sun, sky ambient, sea bounce and a soft highlight.
// 太陽光、天空環境光、海面反光與柔和高光。
vec3 realisticLight(vec3 normal, vec3 view) {
	vec3 toSun = normalize(vec3(uSunDirection.x, 0.34, uSunDirection.z));
	float direct = max(dot(normal, toSun), 0.0) * sunVisibility(normal, toSun);
	vec3 ambient = mix(vec3(0.16, 0.11, 0.17), vec3(0.34, 0.36, 0.58), normal.y * 0.5 + 0.5);

	// Fine grain so large faces are not perfectly uniform.
	// 細顆粒讓大面積不至於完全均勻。
	float grain = 0.88 + 0.24 * hash(floor(vWorld * 5.0));
	vec3 albedo = pow(vColor.rgb, vec3(1.4)) * grain;
	vec3 color = albedo * (ambient + vec3(2.3, 1.35, 0.80) * direct);

	vec3 halfway = normalize(toSun + view);
	float highlight = pow(max(dot(normal, halfway), 0.0), 40.0) * direct;
	float fresnel = pow(1.0 - max(dot(normal, view), 0.0), 4.0);
	return color + vec3(1.2, 0.8, 0.5) * highlight * 0.6 + vec3(0.45, 0.28, 0.30) * fresnel * 0.25;
}

void main() {
	vec3 normal = normalize(vNormal);
	vec3 view = normalize(uCameraPos - vWorld);
	vec3 color = cartoonLight(normal, view);
	if (uStyle == 1) {
		color = realisticLight(normal, view);
	}

	// Alpha stores how much the surface glows by itself.
	// alpha 代表表面自發光的強度。
	color = mix(color, vColor.rgb * 2.6, vColor.a);
	fragColor = vec4(applyFog(color, vWorld), uOpacity);
}
