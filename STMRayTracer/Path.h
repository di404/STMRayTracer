#pragma once
#include "camera.h"
#include "Medium.h"
#include "PBR.h"
#include <vector>

struct Bounce {
    vec3 p;
    const char* name;
};

struct RayPath {
    int x, y, sample = 0, step = 0;
    vec3 escape;
    std::vector<Bounce> hits;
    const char* end = nullptr;

    void record(const hit_record& rec) {
        Material* m = rec.mat_ptr;
        const char* name = "Diffuse";
        if (dynamic_cast<Dielectric*>(m)) name = "Glass";
        if (dynamic_cast<Metal*>(m)) name = "Metal";
        if (dynamic_cast<DiffuseLight*>(m)) name = "Light";
        if (dynamic_cast<Isotropic*>(m)) name = "Smoke";
        if (dynamic_cast<PBR*>(m)) name = "PBR";
        hits.push_back({rec.p,name});
    }
};

// Project the recorded world positions through the same camera as the image.
void draw_path(const RayPath& path, const Camera& cam) {
    auto* draw = ImGui::GetBackgroundDrawList();
    ImVec2 size = ImGui::GetIO().DisplaySize;
    float focus = dot(cam.origin-cam.lower_left_corner,cam.w);
    float zoom = size.y*focus/cam.vertical.length();
    auto project = [&](vec3 p) {
        vec3 d = p-cam.origin;
        float z = -dot(d,cam.w);
        return ImVec2(size.x*.5f + zoom*dot(d,cam.u)/z,
                      size.y*.5f - zoom*dot(d,cam.v)/z);
    };
    for (int i=0; i<path.step; ++i) {
        vec3 p = path.hits[i].p;
        if (dot(cam.origin-p,cam.w) <= 0) continue;
        ImVec2 a = project(p);
        if (i+1 < path.step || (path.step == int(path.hits.size()) && path.escape.squared_length() > 0)) {
            vec3 q = i+1 < path.step ? path.hits[i+1].p : p + path.escape*(p-cam.origin).length();
            float z = dot(cam.origin-q,cam.w);
            float nearZ = dot(cam.origin-p,cam.w)*.001f;
            if (z < nearZ) q = p+(q-p)*((dot(cam.origin-p,cam.w)-nearZ)/dot(q-p,cam.w));
            ImVec2 b = project(q);
            draw->AddLine(a,b,IM_COL32(255,0,0,255));
        }
    }
    for (int i=0; i<path.step; ++i) {
        vec3 p = path.hits[i].p;
        if (dot(cam.origin-p,cam.w) <= 0) continue;
        ImVec2 a = project(p);
        draw->AddCircleFilled(a,3,IM_COL32(0,255,0,255));
    }
}
