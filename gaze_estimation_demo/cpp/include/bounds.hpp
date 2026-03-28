#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <limits>

class Bounds2
{
public:
    glm::vec2 pMin, pMax; // two points to specify the bounding box
    Bounds2()
    {
        float minNum = std::numeric_limits<float>::lowest();
        float maxNum = std::numeric_limits<float>::max();
        pMax = glm::vec2(minNum, minNum);
        pMin = glm::vec2(maxNum, maxNum);
    }
    Bounds2(const glm::vec2& p) : pMin(p), pMax(p) {}
    Bounds2(const glm::vec2& p1, const glm::vec2& p2)
    {
        pMin = glm::min(p1, p2);
        pMax = glm::max(p1, p2);
    }

    glm::vec2 Centroid() { return 0.5f * (pMin + pMax); }

    glm::vec2 Diagonal() const { return pMax - pMin; }
    int maxExtent() const
    {
        glm::vec2 d = Diagonal();
        if (d.x > d.y)
            return 0;
        else
            return 1;
    }

    bool Contains(const glm::vec2& hitPoint) const
    {
        return pMin.x <= hitPoint.x && hitPoint.x <= pMax.x && pMin.y <= hitPoint.y && hitPoint.y <= pMax.y;
    }

};

inline Bounds2 Union(Bounds2 a, Bounds2 b)
{
    return Bounds2(glm::min(a.pMin, b.pMin), glm::max(a.pMax, b.pMax));
}