#include "object_inference_results.hpp"

#include "BVH.hpp"
#include <iostream>

namespace gaze_estimation {
	void ObjectInferenceResults::buildBVH()
	{
		if (this->bvh != nullptr) {
			delete this->bvh;
			this->bvh = nullptr;
		}

		std::vector<DetectedObject*> primitives;
		primitives.reserve(objects.size());
		for (auto& obj : objects) {
			primitives.push_back(&obj);
		}

		this->bvh = new BVHAccel(primitives);
		std::cout << "Build BVHAccel success!" << std::endl;
	}

	ObjectInferenceResults::~ObjectInferenceResults() {
		std::cout << "Destrucrted BVHAccel!" << std::endl;
		if (this->bvh != nullptr) 
		{
			delete this->bvh;
			this->bvh = nullptr;
		}
	}

	// Move constructor
	ObjectInferenceResults::ObjectInferenceResults(ObjectInferenceResults&& other) noexcept
	:   objects(std::move(other.objects)),
		bvh(other.bvh),
		labelMap(other.labelMap)
	{
		other.bvh = nullptr;
		other.labelMap = nullptr;
	}

	// Move assignment
	ObjectInferenceResults& ObjectInferenceResults::operator=(ObjectInferenceResults&& other) noexcept
	{
		if (this != &other) {
			delete bvh;

			objects = std::move(other.objects);
			bvh = other.bvh;
			labelMap = other.labelMap;

			other.bvh = nullptr;
			other.labelMap = nullptr;
		}
		return *this;
	}

	std::vector<DetectedObject*> ObjectInferenceResults::intersect(const glm::vec2& hitPoint)
	{
		if (!bvh)
		{
			return {};
		}
		return bvh->Contains(hitPoint);
	}

	std::string ObjectInferenceResults::getLabel(int index) const
	{
		if (labelMap && index < labelMap->size())
		{
			return (*labelMap)[index];
		}
		return {};
	}

}