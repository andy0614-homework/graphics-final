// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Shape building and GPU upload.
// 形狀建構與 GPU 上傳。
#include "render/mesh.h"

#include <cmath>
#include <cstddef>
#include <glm/gtc/constants.hpp>

namespace render {

namespace {

constexpr int BALL_RINGS = 5;
constexpr int BALL_SIDES = 8;

// Unit direction of one vertex of the ellipsoid.
// 橢球某一頂點的單位方向。
glm::vec3 ballDirection(int ring, int side) {
	const float tilt = glm::pi<float>() * (static_cast<float>(ring) / BALL_RINGS - 0.5f);
	const float turn = glm::two_pi<float>() * side / BALL_SIDES;
	return glm::vec3(std::cos(tilt) * std::sin(turn), std::sin(tilt),
	                 std::cos(tilt) * std::cos(turn));
}

}  // namespace

void Mesh::addTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                       const glm::vec4& color) {
	const glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
	vertices.push_back({a, normal, color});
	vertices.push_back({b, normal, color});
	vertices.push_back({c, normal, color});
}

void Mesh::addQuad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
                   const glm::vec4& color) {
	addTriangle(a, b, c, color);
	addTriangle(a, c, d, color);
}

void Mesh::addBox(const glm::vec3& center, const glm::mat3& halfAxes, const glm::vec4& color) {
	// Each face: one axis as normal, the other two as its sides.
	// 每個面：一軸當法向，另兩軸當邊。
	for (int axis = 0; axis < 3; ++axis) {
		for (float sign : {1.0f, -1.0f}) {
			const glm::vec3 out = halfAxes[axis] * sign;
			const glm::vec3 side = halfAxes[(axis + 1) % 3] * sign;
			const glm::vec3 top = halfAxes[(axis + 2) % 3];
			const glm::vec3 face = center + out;
			addQuad(face - side - top, face + side - top, face + side + top, face - side + top,
			        color);
		}
	}
}

void Mesh::addBlock(const glm::vec3& center, const glm::vec3& size, const glm::vec4& color) {
	const glm::mat3 halfAxes(size.x * 0.5f, 0.0f, 0.0f, 0.0f, size.y * 0.5f, 0.0f, 0.0f, 0.0f,
	                         size.z * 0.5f);
	addBox(center, halfAxes, color);
}

void Mesh::addBeam(const glm::vec3& from, const glm::vec3& to, float thickness,
                   const glm::vec4& color) {
	const glm::vec3 along = to - from;
	const glm::vec3 forward = glm::normalize(along);
	glm::vec3 helper(0.0f, 1.0f, 0.0f);
	if (std::abs(forward.y) > 0.99f) {
		helper = glm::vec3(1.0f, 0.0f, 0.0f);
	}
	const glm::vec3 side = glm::normalize(glm::cross(helper, forward));
	const glm::vec3 other = glm::cross(forward, side);
	const float half = thickness * 0.5f;
	addBox((from + to) * 0.5f, glm::mat3(side * half, other * half, along * 0.5f), color);
}

void Mesh::addFrustum(const glm::vec3& base, float bottomRadius, float topRadius, float height,
                      int sides, const glm::vec4& color) {
	const glm::vec3 top = base + glm::vec3(0.0f, height, 0.0f);
	for (int i = 0; i < sides; ++i) {
		const float a = glm::two_pi<float>() * i / sides;
		const float b = glm::two_pi<float>() * (i + 1) / sides;
		const glm::vec3 da(std::cos(a), 0.0f, std::sin(a));
		const glm::vec3 db(std::cos(b), 0.0f, std::sin(b));
		const glm::vec3 lowA = base + da * bottomRadius;
		const glm::vec3 lowB = base + db * bottomRadius;
		if (topRadius > 0.0f) {
			addQuad(lowB, lowA, top + da * topRadius, top + db * topRadius, color);
			addTriangle(top, top + db * topRadius, top + da * topRadius, color);
			continue;
		}
		addTriangle(lowB, lowA, top, color);
	}
}

void Mesh::addBall(const glm::vec3& center, const glm::vec3& radii, const glm::vec4& color) {
	// Few rings on purpose: the facets are part of the look.
	// 刻意少分段，稜角是風格的一部分。
	for (int i = 0; i < BALL_RINGS; ++i) {
		for (int j = 0; j < BALL_SIDES; ++j) {
			addQuad(center + radii * ballDirection(i, j), center + radii * ballDirection(i, j + 1),
			        center + radii * ballDirection(i + 1, j + 1),
			        center + radii * ballDirection(i + 1, j), color);
		}
	}
}

void Mesh::upload() {
	if (vertexArray == 0) {
		glGenVertexArrays(1, &vertexArray);
		glGenBuffers(1, &vertexBuffer);
	}
	glBindVertexArray(vertexArray);
	glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(),
	             GL_STATIC_DRAW);

	const GLsizei stride = sizeof(Vertex);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
	                      reinterpret_cast<void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
	                      reinterpret_cast<void*>(offsetof(Vertex, normal)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
	                      reinterpret_cast<void*>(offsetof(Vertex, color)));
}

void Mesh::draw() const {
	glBindVertexArray(vertexArray);
	glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
}

void Mesh::clear() {
	vertices.clear();
}

}  // namespace render
