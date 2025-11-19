#pragma once
#include <vector>

// 顶点布局: position.x/y/z, uv.u/v, normal.x/y/z (共 8 floats)
class MeshGenerator {
public:
    static void createUVSphere(int sectorCount, int stackCount, std::vector<float>& outVertices, std::vector<unsigned int>& outIndices) {
        outVertices.clear();
        outIndices.clear();
        const float PI = 3.14159265359f;
        for (int i = 0; i <= stackCount; ++i) {
            float stackAngle = PI / 2 - i * (PI / stackCount); // from pi/2 to -pi/2
            float xy = cosf(stackAngle);
            float z = sinf(stackAngle);
            for (int j = 0; j <= sectorCount; ++j) {
                float sectorAngle = j * (2 * PI / sectorCount);
                float x = xy * cosf(sectorAngle);
                float y = xy * sinf(sectorAngle);
                float s = (float)j / sectorCount;
                float t = (float)i / stackCount;
                // pos
                outVertices.push_back(x);
                outVertices.push_back(y);
                outVertices.push_back(z);
                // uv
                outVertices.push_back(s);
                outVertices.push_back(t);
                // normal (same as pos for unit sphere)
                outVertices.push_back(x);
                outVertices.push_back(y);
                outVertices.push_back(z);
            }
        }
        for (int i = 0; i < stackCount; ++i) {
            int k1 = i * (sectorCount + 1);
            int k2 = k1 + sectorCount + 1;
            for (int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
                if (i != 0) {
                    outIndices.push_back(k1);
                    outIndices.push_back(k2);
                    outIndices.push_back(k1 + 1);
                }
                if (i != (stackCount - 1)) {
                    outIndices.push_back(k1 + 1);
                    outIndices.push_back(k2);
                    outIndices.push_back(k2 + 1);
                }
            }
        }
    }
};
