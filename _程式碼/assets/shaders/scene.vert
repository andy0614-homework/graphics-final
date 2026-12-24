// glsl 330: world geometry. 場景幾何。
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aColor;
uniform mat4 uViewProjection;
uniform mat4 uModel;
uniform vec4 uClipPlane;
out vec3 vWorld;
out vec3 vNormal;
out vec4 vColor;

void main() {
	vec4 world = uModel * vec4(aPosition, 1.0);
	vWorld = world.xyz;
	vNormal = mat3(uModel) * aNormal;
	vColor = aColor;
	gl_ClipDistance[0] = dot(world, uClipPlane);
	gl_Position = uViewProjection * world;
}
