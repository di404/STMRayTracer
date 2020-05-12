#pragma once
#include "vec3.h"
#include "stb_image.h"

float light_angle = 0;

struct Environment {
    int width, height;
    float* data = nullptr;

    void load(const char* path) {
        data = stbi_loadf(path, &width, &height, nullptr, 3);
    }
    ~Environment() { stbi_image_free(data); }

    vec3 sample(vec3 d) const {
        if (!data) return vec3(1,0,1);
        float u = .5f + atan2(d.z(),d.x())/(2*pi) + light_angle/360;
        float v = acos(ffmax(-1,ffmin(1,d.y())))/pi;
        int x = int((u-floor(u))*width);
        int y = int(v*(height-1));
        const float* rgb = data + 3*(y*width+x);
        return vec3(rgb[0],rgb[1],rgb[2]);
    }
};

Environment studio;
