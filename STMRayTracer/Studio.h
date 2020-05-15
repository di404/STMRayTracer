#pragma once
#include <algorithm>
#include <vector>
#include "vec3.h"
#include "stb_image.h"

float light_angle = 20;

struct Environment {
    int width, height;
    float* data = nullptr;
    std::vector<double> cdf;

    double luminance(int i) const {
        const float* c = data + 3*i;
        return .2126*c[0] + .7152*c[1] + .0722*c[2];
    }

    void load(const char* path) {
        data = stbi_loadf(path, &width, &height, nullptr, 3);
        if (!data) return;
        double total = 0;
        for (int y=0; y<height; y++) {
            double area = 2*pi/width * (cos(pi*y/height)-cos(pi*(y+1)/height));
            for (int x=0; x<width; x++) {
                total += luminance(y*width+x)*area;
                cdf.push_back(total);
            }
        }
    }
    ~Environment() { stbi_image_free(data); }

    int pixel(vec3 d) const {
        double u = .5 + atan2(d.z(),d.x())/(2*pi) + light_angle/360.;
        double v = acos(ffmax(-1,ffmin(1,d.y())))/pi;
        int x = int((u-floor(u))*width);
        int y = std::min(int(v*height),height-1);
        return y*width+x;
    }

    vec3 sample(vec3 d) const {
        if (!data) return vec3(1,0,1);
        const float* rgb = data + 3*pixel(d);
        return vec3(rgb[0],rgb[1],rgb[2]);
    }

    float pdf(vec3 d) const {
        return luminance(pixel(d))/cdf.back();
    }

    vec3 direction() const {
        double value = random_double()*cdf.back();
        int i = std::upper_bound(cdf.begin(),cdf.end(),value)-cdf.begin();
        int x = i%width, y = i/width;
        double phi = 2*pi*((x+random_double())/width - .5 - light_angle/360.);
        double top = cos(pi*y/height), bottom = cos(pi*(y+1)/height);
        double h = top + (bottom-top)*random_double();
        double r = sqrt(1-h*h);
        return vec3(r*cos(phi),h,r*sin(phi));
    }
};

Environment studio;
