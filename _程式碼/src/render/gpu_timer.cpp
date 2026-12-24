// c++17 + opengl 3.3 (glad 2.0.8)
// A ring of timer queries; results are read a few frames later.
// 計時查詢環；結果晚幾幀再讀。
#include "render/gpu_timer.h"

namespace render {

void GpuTimer::begin() {
	if (queries[0] == 0) {
		glGenQueries(QUERY_COUNT, queries);
	}

	while (read < written) {
		GLint isReady = 0;
		glGetQueryObjectiv(queries[read % QUERY_COUNT], GL_QUERY_RESULT_AVAILABLE, &isReady);
		if (!isReady) {
			break;
		}
		GLuint64 nanoseconds = 0;
		glGetQueryObjectui64v(queries[read % QUERY_COUNT], GL_QUERY_RESULT, &nanoseconds);
		latest = static_cast<float>(nanoseconds) / 1000000.0f;
		++read;
	}

	// Skip this frame when every query is still in flight.
	// 查詢全部還在處理時，略過本幀。
	isMeasuring = written - read < QUERY_COUNT;
	if (isMeasuring) {
		glBeginQuery(GL_TIME_ELAPSED, queries[written % QUERY_COUNT]);
	}
}

void GpuTimer::end() {
	if (!isMeasuring) {
		return;
	}
	glEndQuery(GL_TIME_ELAPSED);
	++written;
}

float GpuTimer::milliseconds() const {
	return latest;
}

}  // namespace render
