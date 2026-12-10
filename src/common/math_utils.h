#pragma once

namespace math_utils {
    bool  WorldToScreen(float x, float y, float z,
                        const float* matrix,
                        int screenW, int screenH,
                        float& outX, float& outY);
    void  CalcAngle(const float* src, const float* dst, float* outAngles);
    void  NormalizeAngles(float* angles);
    float Distance3D(const float* a, const float* b);
}
