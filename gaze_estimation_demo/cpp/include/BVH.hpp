#pragma once

#include "bounds.hpp"
#include <vector>


// Forward declaraion
struct BVHBuildNode;

namespace gaze_estimation {
    struct DetectedObject;
}

// BVHAccel Declarations
//inline int leafNodes, totalLeafNodes, totalPrimitives, interiorNodes;
class BVHAccel {

public:
    // BVHAccel Public Methods
    BVHAccel(std::vector<gaze_estimation::DetectedObject*> p, int maxPrimsInNode = 1);
    ~BVHAccel();

    BVHAccel(const BVHAccel&) = delete;
    BVHAccel& operator=(const BVHAccel&) = delete;
public:
    BVHBuildNode* root;

    std::vector<gaze_estimation::DetectedObject*> Contains(const glm::vec2& hitPoint);
private:
    // BVHAccel Private Methods
    const int maxPrimsInNode;
    std::vector<gaze_estimation::DetectedObject*> primitives;
    
    BVHBuildNode* recursiveBuild(std::vector<gaze_estimation::DetectedObject*>objects);
    //BVHBuildNode* recursiveBuildWithSAH(std::vector<DetectedObject*> objects);
    void recursiveDelete(BVHBuildNode* node);
    
    void getContains(BVHBuildNode* node, const glm::vec2& hitPoint, std::vector<gaze_estimation::DetectedObject*>& hitObjects);
};

struct BVHBuildNode {
    Bounds2 bounds;
    BVHBuildNode *left;
    BVHBuildNode *right;
    gaze_estimation::DetectedObject* object;

public:
    // BVHBuildNode Public Methods
    BVHBuildNode() : bounds(), left(nullptr), right(nullptr), object(nullptr) {}
};