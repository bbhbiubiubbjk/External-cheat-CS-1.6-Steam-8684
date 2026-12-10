#include "math_utils.h"
#include <cmath>

namespace math_utils {

    bool WorldToScreen(float x, float y, float z, const float* m, int w, int h, float& outX, float& outY) {
        float clipW = m[3]*x + m[7]*y + m[11]*z + m[15];
        if (clipW < 0.001f) return false;
        float clipX = m[0]*x + m[4]*y + m[8] *z + m[12];
        float clipY = m[1]*x + m[5]*y + m[9] *z + m[13];
        outX = (w / 2.0f) * (1.0f + (clipX / clipW));
        outY = (h / 2.0f) * (1.0f - (clipY / clipW));
        return true;
    }

    void CalcAngle(const float* src, const float* dst, float* out) {
        float dx = dst[0] - src[0];
        float dy = dst[1] - src[1];
        float dz = dst[2] - src[2];
        float hyp = sqrtf(dx*dx + dy*dy);
        out[0] = -atan2f(dz, hyp) * (180.0f / 3.14159265f);
        out[1] = atan2f(dy, dx) * (180.0f / 3.14159265f);
        out[2] = 0.0f;
    }

    void NormalizeAngles(float* a) {
        while (a[0] < -89.0f)  a[0] += 360.0f;
        while (a[0] >  89.0f)  a[0] -= 360.0f;
        while (a[1] < -180.0f) a[1] += 360.0f;
        while (a[1] >  180.0f) a[1] -= 360.0f;
    }

    float Distance3D(const float* a, const float* b) {
        float dx = a[0]-b[0], dy = a[1]-b[1], dz = a[2]-b[2];
        return sqrtf(dx*dx + dy*dy + dz*dz);
    }
}