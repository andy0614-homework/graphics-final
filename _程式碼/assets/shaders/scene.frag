// glsl 330: cel shading with rim light. 色階著色加邊緣光。
in vec3 vWorld;
in vec3 vNormal;
in vec4 vColor;
uniform float uOpacity;
out vec4 fragColor;

void main() {
	vec3 normal = normalize(vNormal);
	vec3 view = normalize(uCameraPos - vWorld);
	float light = dot(normal, uSunDirection);

	// Three flat bands instead of a smooth falloff.
	// 用三段平塗色階取代平滑漸層。
	vec3 shade = vec3(0.34, 0.30, 0.55);
	shade = mix(shade, vec3(0.70, 0.52, 0.62), smoothstep(-0.02, 0.02, light));
	shade = mix(shade, vec3(1.18, 0.92, 0.72), smoothstep(0.48, 0.52, light));
	vec3 color = vColor.rgb * shade;

	float rim = smoothstep(0.62, 0.68, 1.0 - max(dot(normal, view), 0.0));
	color += vec3(1.0, 0.55, 0.35) * rim * smoothstep(-0.4, 0.3, light) * 0.35;

	// Alpha stores how much the surface glows by itself.
	// alpha 代表表面自發光的強度。
	color = mix(color, vColor.rgb * 2.6, vColor.a);
	fragColor = vec4(applyFog(color, vWorld), uOpacity);
}
