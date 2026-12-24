// c++17 + opengl 3.3 (glad 2.0.8)
// Shader loading and error reporting.
// shader 載入與錯誤回報。
#include "render/shader.h"

#include "core/log.h"

#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>

namespace render {
namespace {

// Read a whole text file; empty when missing.
// 讀取整個文字檔；找不到時回傳空字串。
std::string readText(const std::filesystem::path& path) {
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		LOG_ERROR("cannot open " + path.u8string());
		return "";
	}
	std::ostringstream text;
	text << file.rdbuf();
	return text.str();
}

// Compile one stage; 0 on failure.
// 編譯一個階段；失敗回傳 0。
GLuint compileStage(GLenum stage, const std::string& source, const std::string& name) {
	const GLuint shader = glCreateShader(stage);
	const char* text = source.c_str();
	glShaderSource(shader, 1, &text, nullptr);
	glCompileShader(shader);

	GLint isCompiled = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &isCompiled);
	if (!isCompiled) {
		char info[2048] = "";
		glGetShaderInfoLog(shader, sizeof(info), nullptr, info);
		LOG_ERROR("compile " + name + ": " + info);
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

}  // namespace

bool Shader::load(const std::filesystem::path& folder, const std::string& vertexName,
                  const std::string& fragmentName) {
	const std::string header = "#version 330 core\n" + readText(folder / "common.glsl");
	const GLuint vertex =
	    compileStage(GL_VERTEX_SHADER, header + readText(folder / vertexName), vertexName);
	const GLuint fragment =
	    compileStage(GL_FRAGMENT_SHADER, header + readText(folder / fragmentName), fragmentName);
	if (vertex == 0 || fragment == 0) {
		return false;
	}

	program = glCreateProgram();
	glAttachShader(program, vertex);
	glAttachShader(program, fragment);
	glLinkProgram(program);
	glDeleteShader(vertex);
	glDeleteShader(fragment);

	GLint isLinked = 0;
	glGetProgramiv(program, GL_LINK_STATUS, &isLinked);
	if (!isLinked) {
		LOG_ERROR("link " + vertexName + " + " + fragmentName);
		return false;
	}
	return true;
}

void Shader::use() const {
	glUseProgram(program);
}

GLint Shader::location(const char* name) const {
	return glGetUniformLocation(program, name);
}

void Shader::set(const char* name, float value) const {
	glUniform1f(location(name), value);
}

void Shader::set(const char* name, int value) const {
	glUniform1i(location(name), value);
}

void Shader::set(const char* name, const glm::vec2& value) const {
	glUniform2fv(location(name), 1, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::vec3& value) const {
	glUniform3fv(location(name), 1, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::vec4& value) const {
	glUniform4fv(location(name), 1, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::mat4& value) const {
	glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}

}  // namespace render
