// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Flat-shaded low-poly mesh and shape builders.
// 平面著色低多邊形網格與形狀建構函式。
#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

namespace render {

// color.a is the self-glow amount.
// color.a 是自發光強度。
struct Vertex {
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec4 color;
};

class Mesh {
public:
	// Triangle with a face normal (corners counter-clockwise).
	// 帶面法向量的三角形（逆時針）。
	void addTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
	                 const glm::vec4& color);

	void addQuad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
	             const glm::vec4& color);

	// Box given by its centre, half axes and colour.
	// 以中心、三個半軸與顏色定義的方塊。
	void addBox(const glm::vec3& center, const glm::mat3& halfAxes, const glm::vec4& color);

	// Axis-aligned box of the given size.
	// 指定尺寸的軸向方塊。
	void addBlock(const glm::vec3& center, const glm::vec3& size, const glm::vec4& color);

	// Square beam between two points.
	// 兩點之間的方形桿件。
	void addBeam(const glm::vec3& from, const glm::vec3& to, float thickness,
	             const glm::vec4& color);

	// Upright frustum; topRadius 0 makes a cone.
	// 直立截頭錐；topRadius 為 0 即圓錐。
	void addFrustum(const glm::vec3& base, float bottomRadius, float topRadius, float height,
	                int sides, const glm::vec4& color);

	// Low-poly ellipsoid with the given radii.
	// 指定三軸半徑的低多邊形橢球。
	void addBall(const glm::vec3& center, const glm::vec3& radii, const glm::vec4& color);

	// Send the vertices to the GPU (safe to call again).
	// 把頂點送到 GPU（可重複呼叫）。
	void upload();

	void draw() const;
	void clear();

private:
	std::vector<Vertex> vertices;
	GLuint vertexArray = 0;
	GLuint vertexBuffer = 0;
};

}  // namespace render
