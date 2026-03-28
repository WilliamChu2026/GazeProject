#pragma once

#include "bounds.hpp"

#include <glm/glm.hpp>
#include <vector>
#include <string>

class BVHAccel;

namespace gaze_estimation {
struct DetectedObject {
	int class_id;
	float score;
	glm::vec2 top_left;
	glm::vec2 bot_right;
	glm::vec2 sc_top_left;
	glm::vec2 sc_bot_right;
	Bounds2 getBounds() { return Bounds2(sc_top_left, sc_bot_right); }
	DetectedObject(int class_id, float score, glm::vec2 topleft, glm::vec2 botright)
		: class_id(class_id), score(score), top_left(topleft), bot_right(botright) 
	{
	}
};

class ObjectInferenceResults
{
public:
	std::vector<DetectedObject> objects;
	BVHAccel* bvh = nullptr;

public:
	ObjectInferenceResults() = default;
	~ObjectInferenceResults();

	ObjectInferenceResults(const ObjectInferenceResults&) = delete;
	ObjectInferenceResults& operator=(const ObjectInferenceResults&) = delete;

	// When return inferResults, it will be called
	ObjectInferenceResults(ObjectInferenceResults&& other) noexcept;
	// When applying a = std::move(b), it will be called
	ObjectInferenceResults& operator=(ObjectInferenceResults&& other) noexcept;
public:
	// for using interset function, should buildBVH() first
	void buildBVH();
	std::vector<DetectedObject*> intersect(const glm::vec2& hitPoint);

	void setLabelMap(std::vector<std::string>* pLabelMap) { labelMap = pLabelMap; }

	std::string getLabel(int index) const;
private:
	const std::vector<std::string>* labelMap = nullptr;
};
}  // namespace gaze_estimation