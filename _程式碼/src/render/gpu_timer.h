// c++17 + opengl 3.3 (glad 2.0.8)
// Measures GPU time without stalling the pipeline.
// 量測 GPU 時間且不讓管線停頓。
#pragma once

#include <glad/gl.h>

namespace render {

class GpuTimer {
public:
	void begin();
	void end();

	// Latest finished measurement.
	// 最近一次完成的量測值。
	float milliseconds() const;

private:
	static constexpr int QUERY_COUNT = 4;

	GLuint queries[QUERY_COUNT] = {};
	int written = 0;
	int read = 0;
	bool isMeasuring = false;
	float latest = 0.0f;
};

}  // namespace render
