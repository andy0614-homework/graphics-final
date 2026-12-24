// glsl 330: sine-wave sea surface. 正弦波海面。
layout(location = 0) in vec3 aPosition;
uniform mat4 uViewProjection;
out vec3 vWorld;
out vec4 vClip;

void main() {
	vec3 world = aPosition;
	world.y = sin(dot(world.xz, vec2(0.21, 0.11)) + uTime * 1.3) * 0.22
		+ sin(dot(world.xz, vec2(-0.09, 0.27)) + uTime * 1.7) * 0.14;
	vWorld = world;
	vClip = uViewProjection * vec4(world, 1.0);
	gl_Position = vClip;
}
