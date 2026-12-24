// c++17 + opengl 3.3 (glad 2.0.8) + glm 1.0.3
// Compiles shader files and sets uniforms.
// 編譯 shader 檔並設定 uniform。
#pragma once

#include <filesystem>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

namespace render {

class Shader {
public:
	// Build a program; common.glsl is prepended to both stages.
	// 建立 program；兩個階段都會接上 common.glsl。
	bool load(const std::filesystem::path& folder, const std::string& vertexName,
	          const std::string& fragmentName);

	void use() const;
	void set(const char* name, float value) const;
	void set(const char* name, int value) const;
	void set(const char* name, const glm::vec2& value) const;
	void set(const char* name, const glm::vec3& value) const;
	void set(const char* name, const glm::vec4& value) const;
	void set(const char* name, const glm::mat4& value) const;

private:
	GLint location(const char* name) const;

	GLuint program = 0;
};

}  // namespace render
