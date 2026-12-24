// glsl 330: final image in four styles: cartoon, realistic, ASCII and pencil.
// 最終畫面的四種風格：卡通、寫實、ASCII、鉛筆。
in vec2 vUv;
uniform sampler2D uImage;
uniform sampler2D uBloom;
uniform sampler2D uDepth;
uniform vec2 uTexel;
uniform float uNear;
uniform float uFar;
uniform float uUiScale;
out vec4 fragColor;

// Depth buffer value to view distance. 深度值換成視距。
float viewDistance(vec2 uv) {
	float depth = texture(uDepth, uv).r;
	return 2.0 * uNear * uFar / (uFar + uNear - (depth * 2.0 - 1.0) * (uFar - uNear));
}

float luminance(vec3 color) {
	return dot(color, vec3(0.299, 0.587, 0.114));
}

float random(vec2 p) {
	return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

// Smooth value noise. 平滑雜訊。
float noise(vec2 p) {
	vec2 cell = floor(p);
	vec2 part = smoothstep(0.0, 1.0, fract(p));
	float low = mix(random(cell), random(cell + vec2(1.0, 0.0)), part.x);
	float high = mix(random(cell + vec2(0.0, 1.0)), random(cell + vec2(1.0, 1.0)), part.x);
	return mix(low, high, part.y);
}

// Silhouette strength from the second derivative of depth.
// 由深度二階差求輪廓強度。
float depthEdge(vec2 uv, float width) {
	vec2 stepX = vec2(uTexel.x * width, 0.0);
	vec2 stepY = vec2(0.0, uTexel.y * width);
	float center = viewDistance(uv);
	float edge = abs(viewDistance(uv + stepX) + viewDistance(uv - stepX) - 2.0 * center)
		+ abs(viewDistance(uv + stepY) + viewDistance(uv - stepY) - 2.0 * center);
	return smoothstep(0.05, 0.10, edge / center) * (1.0 - smoothstep(90.0, 220.0, center));
}

// Brightness change between neighbours. 相鄰亮度變化。
vec2 colorGradient(vec2 uv, vec2 reach) {
	float right = luminance(texture(uImage, uv + vec2(reach.x, 0.0)).rgb);
	float left = luminance(texture(uImage, uv - vec2(reach.x, 0.0)).rgb);
	float up = luminance(texture(uImage, uv + vec2(0.0, reach.y)).rgb);
	float down = luminance(texture(uImage, uv - vec2(0.0, reach.y)).rgb);
	return vec2(right - left, up - down);
}

// Soft shoulder so bright areas do not clip harshly.
// 柔和壓縮高光，避免死白。
vec3 softClip(vec3 color) {
	vec3 over = max(color - 0.8, 0.0);
	return min(color, 0.8) + 0.2 * (1.0 - exp(-over * 3.0));
}

vec3 cartoonStyle() {
	vec3 color = texture(uImage, vUv).rgb;
	color = mix(color, vec3(0.10, 0.06, 0.18), depthEdge(vUv, 1.0) * 0.85);
	color += texture(uBloom, vUv).rgb * 0.85;
	vec2 fromCenter = vUv - 0.5;
	color *= 1.0 - dot(fromCenter, fromCenter) * 0.45;
	return softClip(color);
}

// Filmic tone curve (Narkowicz fit of ACES). 電影感色調曲線。
vec3 realisticStyle() {
	vec3 color = texture(uImage, vUv).rgb + texture(uBloom, vUv).rgb * 0.45;
	color *= 0.85;
	color = (color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14);
	vec2 fromCenter = vUv - 0.5;
	color *= 1.0 - dot(fromCenter, fromCenter) * 0.55;
	color += (random(vUv * 911.0 + fract(uTime)) - 0.5) * 0.018;
	return color;
}

// 5x5 bitmaps, one bit per dot, from dim to dense.
// 5x5 點陣字，一點一位元，由疏到密。
int glyph(int level) {
	int shapes[10] = int[](0, 4096, 131200, 14336, 459200, 145536, 22511061, 11512810,
		32041914, 33554431);
	return shapes[level];
}

// Direction strokes: | / - \ . 方向筆畫。
int strokeGlyph(vec2 gradient) {
	float angle = atan(gradient.y, gradient.x);
	int sector = int(floor(mod(angle + 3.14159 / 8.0, 3.14159) / (3.14159 / 4.0)));
	int strokes[4] = int[](4329604, 17043521, 14336 * 2, 1118480);
	return strokes[sector];
}

vec3 asciiStyle() {
	// One screen pixel per glyph dot keeps outlines fine.
	// 字點一點一像素，輪廓才細緻。
	vec2 cell = vec2(6.0, 7.0) * max(1.0, floor(uUiScale));
	vec2 index = floor(gl_FragCoord.xy / cell);
	vec2 center = (index + 0.5) * cell * uTexel;
	vec3 color = texture(uImage, center).rgb + texture(uBloom, center).rgb * 0.7;

	float brightness = clamp(pow(luminance(color), 0.75), 0.0, 1.0);
	int shape = glyph(int(brightness * 9.0 + 0.5));
	vec2 gradient = colorGradient(center, cell * uTexel);
	float outline = depthEdge(center, cell.x * 0.5);
	if (outline > 0.4 || length(gradient) > 0.45) {
		shape = strokeGlyph(gradient);
	}

	vec2 local = fract(gl_FragCoord.xy / cell) * vec2(6.0, 7.0) - vec2(0.0, 1.0);
	ivec2 dotIndex = ivec2(floor(local));
	float on = 0.0;
	if (dotIndex.x >= 0 && dotIndex.x < 5 && dotIndex.y >= 0 && dotIndex.y < 5) {
		on = float((shape >> (dotIndex.x + dotIndex.y * 5)) & 1);
	}

	// Keep the hue, raise the brightness of the characters.
	// 保留色相，提亮字元。
	vec3 ink = color / max(max(color.r, max(color.g, color.b)), 0.001);
	ink *= 0.35 + 0.75 * brightness;
	return mix(color * 0.22, softClip(ink * 1.2), on);
}

// Parallel pencil strokes at one angle. 單一角度的平行鉛筆線。
float hatch(vec2 pixel, float angle, float spacing) {
	vec2 direction = vec2(cos(angle), sin(angle));
	float across = dot(pixel, vec2(-direction.y, direction.x));
	float along = dot(pixel, direction);
	across += noise(vec2(along * 0.02, across * 0.11)) * spacing * 0.8;
	float line = abs(fract(across / spacing) - 0.5) * spacing;
	float grain = 0.55 + 0.45 * noise(vec2(along * 0.15, across * 0.7));
	return (1.0 - smoothstep(0.5, 1.4, line)) * grain;
}

vec3 pencilStyle() {
	vec2 pixel = gl_FragCoord.xy / uUiScale;

	// Redraw the wobble a few times a second, like animated drawings.
	// 每秒重畫幾次抖動，像手繪動畫。
	float tick = floor(uTime * 7.0) * 17.0;
	vec2 wobble = vec2(noise(pixel * 0.03 + tick), noise(pixel * 0.03 - tick)) - 0.5;
	vec2 uv = vUv + wobble * uTexel * 4.0;

	vec3 color = texture(uImage, uv).rgb + texture(uBloom, uv).rgb * 0.3;
	float tone = clamp(luminance(color), 0.0, 1.0);

	// Paper with a faint square grid. 帶淡格線的紙。
	vec3 paper = vec3(0.955, 0.945, 0.915) - noise(pixel * 0.7) * 0.05;
	vec2 grid = abs(fract(pixel / 26.0) - 0.5) * 26.0;
	paper = mix(paper, vec3(0.66, 0.74, 0.86), (1.0 - smoothstep(11.8, 13.0, max(grid.x, grid.y))) * 0.35);

	// Light coloured-pencil wash. 淡彩色鉛筆底色。
	vec3 hue = mix(vec3(tone), color, 1.5);
	vec3 wash = paper * mix(vec3(1.0), clamp(hue + 0.42, 0.0, 1.0), 0.75);

	float shade = hatch(pixel, 0.75, 7.0) * (1.0 - smoothstep(0.20, 0.50, tone));
	shade += hatch(pixel, -0.75, 7.0) * (1.0 - smoothstep(0.12, 0.30, tone));
	shade += hatch(pixel, 0.05, 5.0) * (1.0 - smoothstep(0.08, 0.22, tone));

	float line = max(depthEdge(uv, 1.6), smoothstep(0.12, 0.35, length(colorGradient(uv, uTexel * 1.5))));
	line = max(line, depthEdge(vUv - wobble * uTexel * 5.0, 1.0) * 0.6);
	line *= 0.65 + 0.35 * noise(pixel * 0.35);

	vec3 blueInk = vec3(0.16, 0.19, 0.46);
	return mix(wash, blueInk, clamp(line + shade * 0.42, 0.0, 0.95));
}

void main() {
	vec3 color = cartoonStyle();
	if (uStyle == 1) {
		color = realisticStyle();
	} else if (uStyle == 2) {
		color = asciiStyle();
	} else if (uStyle == 3) {
		color = pencilStyle();
	}
	fragColor = vec4(color, 1.0);
}
