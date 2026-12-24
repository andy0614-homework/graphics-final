// glsl 330: one triangle covering the screen. 覆蓋全螢幕的單一三角形。
out vec2 vUv;

void main() {
	vUv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
	gl_Position = vec4(vUv * 2.0 - 1.0, 0.0, 1.0);
}
