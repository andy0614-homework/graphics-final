// glsl 330: reflection, refraction, foam and sun glitter. 反射、折射、浪花與陽光亮斑。
in vec3 vWorld;
in vec4 vClip;
uniform sampler2D uReflection;
uniform sampler2D uRefraction;
uniform sampler2D uRefractionDepth;
uniform float uNear;
uniform float uFar;
uniform int uWaveOctaves;
out vec4 fragColor;

// Depth buffer value to view distance. 深度值換成視距。
float viewDistance(float depth) {
	return 2.0 * uNear * uFar / (uFar + uNear - (depth * 2.0 - 1.0) * (uFar - uNear));
}

// Surface slope from many small waves. 由多組小波浪求表面斜率。
vec3 waveNormal(vec2 p) {
	vec2 slope = vec2(0.0);
	vec2 direction = vec2(0.8, 0.6);
	float frequency = 0.25;
	for (int i = 0; i < uWaveOctaves; ++i) {
		float phase = dot(p, direction) * frequency + uTime * (1.0 + float(i) * 0.35);
		slope += direction * cos(phase) * 0.055;
		direction = mat2(0.36, 0.93, -0.93, 0.36) * direction;
		frequency *= 1.55;
	}
	return normalize(vec3(-slope.x, 1.0, -slope.y));
}

void main() {
	vec2 uv = vClip.xy / vClip.w * 0.5 + 0.5;
	vec3 normal = waveNormal(vWorld.xz);
	vec3 view = normalize(uCameraPos - vWorld);
	vec2 offset = normal.xz * 0.055;

	float surface = viewDistance(gl_FragCoord.z);
	float thickness = viewDistance(texture(uRefractionDepth, uv).r) - surface;

	// The reflection target was rendered with a mirrored camera.
	// 反射貼圖是用鏡像攝影機畫出來的。
	vec3 reflection = texture(uReflection, clamp(uv + offset, 0.002, 0.998)).rgb;
	vec3 refraction = texture(uRefraction, clamp(uv - offset * 0.6, 0.002, 0.998)).rgb;
	vec3 deep = vec3(0.03, 0.17, 0.33);
	refraction = mix(refraction * vec3(0.55, 0.95, 0.95), deep, clamp(thickness / 8.0, 0.0, 0.94));

	float fresnel = 0.12 + 0.88 * pow(1.0 - max(dot(view, normal), 0.0), 3.0);
	vec3 color = mix(refraction, reflection, clamp(fresnel, 0.0, 1.0));

	float glint = pow(max(dot(reflect(-view, normal), uSunDirection), 0.0), 140.0);
	float sparkle = smoothstep(0.35, 0.45, glint);
	if (uStyle == 1) {
		sparkle = glint;
	}
	color += vec3(2.2, 1.35, 0.7) * sparkle;

	// Cartoon foam rings where the water is shallow.
	// 淺水處的卡通浪花圈。
	float ripple = sin(thickness * 5.0 - uTime * 2.2 + sin(vWorld.x * 0.7) + sin(vWorld.z * 0.6));
	float foam = max(1.0 - step(0.55, thickness),
		(1.0 - step(2.2, thickness)) * step(0.86, ripple));
	if (uStyle == 1) {
		foam = (1.0 - smoothstep(0.0, 1.1, thickness)) * 0.6;
	}
	color = mix(color, vec3(1.0, 0.88, 0.82), foam * 0.85);

	fragColor = vec4(applyFog(color, vWorld), 1.0);
}
