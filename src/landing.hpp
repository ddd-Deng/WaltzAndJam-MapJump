#pragma once
#include "atlas.hpp"
#include <optional>
struct Hit {
    V3 point, normal;
    uint32_t face;
    float distance;
    V2 uv;
    int collider;
};
static_assert(sizeof(Hit) == 44);
struct Floor {
    Obj physics = cls("Physics", "UnityEngine.PhysicsModule");
    int mask, obstacles, ignoreTriggers = 1;
    float radius, height;
    explicit Floor(Obj p) {
        mask = field<int>(p, "CheckGroundLayerMask");
        obstacles = field<int>(p, "ObstacleLayerMask") | mask;
        radius = get<float>(p, "get_Radius") * .92f;
        height = get<float>(p, "get_Height");
    }
    bool blocked(V3 pos) {
        V3 a = pos, b = pos;
        a.y += radius + .12f;
        b.y += height - radius;
        return unbox<bool>(
            invoke(physics, nullptr, "CheckCapsule", {&a, &b, &radius, &obstacles, &ignoreTriggers}));
    }
    optional<V3> scan(Target t, V3 current, Obj volume) {
        auto& p = t.piece;
        auto q = t.pos;
        auto c = p.center, e = p.extent;
        float best = 1e9f;
        optional<V3> dest;
        auto sample = [&](float x, float z, float lateralCost) {
            float high = c.y + e.y + 0.1f;
            float low = c.y - e.y - 0.1f;
            if (p.side) {
                high = min(high, q.y + 2.6f);
                low = max(low, q.y - 6);
            }
            if (high <= low)
                return;
            V3 origin{x, high, z}, down{0, -1, 0};
            float d = high - low;
            Obj hits = invoke(physics, nullptr, "RaycastAll", {&origin, &down, &d, &mask, &ignoreTriggers},
                              "Vector3");
            if (!hits)
                return;
            // IL2CPP single-dimensional array header on Windows x64.
            auto raw = static_cast<unsigned char*>(hits) + 4 * sizeof(void*);
            for (uintptr_t i = 0; i < array_length(hits); i++) {
                Hit h;
                memcpy(&h, raw + i * sizeof h, sizeof h);
                if (h.normal.y < .68f)
                    continue;
                V3 pt = h.point;
                float dy = abs(pt.y - (p.side ? q.y : clamp(current.y, c.y - e.y, c.y + e.y)));
                float score = lateralCost + dy * (p.side ? 1.f : .075f);
                if (score >= best)
                    continue;
                V3 inside = pt;
                inside.y += height * .4f;
                if (volume && !get(volume, "IsInsideCollider", {&inside}))
                    continue;
                if (blocked(pt))
                    continue;
                pt.y += .16f;
                dest = pt;
                best = score;
            }
        };
        if (p.side) {
            float depth = abs(sinf(p.angle)) * e.x + abs(cosf(p.angle)) * e.z;
            for (float offset = 0; offset <= depth; offset += .8f) {
                for (int s : {1, -1}) {
                    if (!offset && s < 0)
                        continue;
                    sample(q.x - s * offset * sinf(p.angle), q.z + s * offset * cosf(p.angle),
                           offset * .14f);
                }
                if (best < .14f * (offset + .8f))
                    break;
            }
        } else {
            sample(q.x, q.z, 0);
            if (!dest)
                for (float r : {.7f, 1.4f, 2.1f, 2.8f}) {
                    for (int i = 0; i < 12; i++) {
                        float x = q.x + r * cosf(i * .5235988f), z = q.z + r * sinf(i * .5235988f);
                        if (abs(x - c.x) <= e.x && abs(z - c.z) <= e.z)
                            sample(x, z, r);
                    }
                    if (dest)
                        break;
                }
        }
        return dest;
    }
};
