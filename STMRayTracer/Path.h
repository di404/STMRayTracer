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
    vec3 origin, escape;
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
