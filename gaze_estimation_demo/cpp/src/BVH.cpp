#include "BVH.hpp"

#include "object_inference_results.hpp"

#include <vector>
#include <algorithm>
#include <cassert>

BVHAccel::BVHAccel(std::vector<gaze_estimation::DetectedObject*> p, int maxPrimsInNode)
    : maxPrimsInNode(std::min(255, maxPrimsInNode)),
      primitives(std::move(p))
{
    if (primitives.empty())
        return;

    root = recursiveBuild(primitives);
}

BVHAccel::~BVHAccel() {
    if (root) {
        recursiveDelete(root);
    }
}

void BVHAccel::recursiveDelete(BVHBuildNode* node) {
    if (node == nullptr) return;

    recursiveDelete(node->left);
    recursiveDelete(node->right);

    delete node;
}

std::vector<gaze_estimation::DetectedObject*> BVHAccel::Contains(const glm::vec2& hitPoint)
{
    std::vector<gaze_estimation::DetectedObject*> hitObjects;
    hitObjects.reserve(5);
    if (root) 
        getContains(root, hitPoint, hitObjects);

    return hitObjects;
}

void BVHAccel::getContains(BVHBuildNode* node, const glm::vec2& hitPoint, std::vector<gaze_estimation::DetectedObject*>& hitObjects)
{
    if (!node->bounds.Contains(hitPoint))
        return;

    // Leaf node
    if (node->left == nullptr && node->right == nullptr)
    {
        if (node->object)
            hitObjects.push_back(node->object);

        return;
    }

    if (node->left)
        getContains(node->left, hitPoint, hitObjects);

    if (node->right)
        getContains(node->right, hitPoint, hitObjects);
}

BVHBuildNode* BVHAccel::recursiveBuild(std::vector<gaze_estimation::DetectedObject*> objects)
{
    BVHBuildNode* node = new BVHBuildNode();

    if (objects.size() == 1) {
        // Create leaf _BVHBuildNode_
        node->bounds = objects[0]->getBounds();
        node->object = objects[0];
        node->left = nullptr;
        node->right = nullptr;
        return node;
    }
    else if (objects.size() == 2) {
        node->left = recursiveBuild(std::vector{objects[0]});
        node->right = recursiveBuild(std::vector{objects[1]});

        node->bounds = Union(node->left->bounds, node->right->bounds);
        return node;
    }
    else {
        Bounds2 centroidBounds;
        for (int i = 0; i < objects.size(); ++i)
            centroidBounds =
                Union(centroidBounds, objects[i]->getBounds().Centroid());
        int dim = centroidBounds.maxExtent();
        switch (dim) {
        case 0:
            std::sort(objects.begin(), objects.end(), [](auto f1, auto f2) {
                return f1->getBounds().Centroid().x <
                    f2->getBounds().Centroid().x;
                });
            break;
        case 1:
            std::sort(objects.begin(), objects.end(), [](auto f1, auto f2) {
                return f1->getBounds().Centroid().y <
                    f2->getBounds().Centroid().y;
                });
            break;
        }

        auto beginning = objects.begin();
        auto middling = objects.begin() + (objects.size() / 2);
        auto ending = objects.end();

        auto leftshapes = std::vector<gaze_estimation::DetectedObject*>(beginning, middling);
        auto rightshapes = std::vector<gaze_estimation::DetectedObject*>(middling, ending);

        assert(objects.size() == (leftshapes.size() + rightshapes.size()));

        node->left = recursiveBuild(leftshapes);
        node->right = recursiveBuild(rightshapes);

        node->bounds = Union(node->left->bounds, node->right->bounds);
    }

    return node;
}

