#pragma once
#include "material.h"

class PBR : public Material {
public:
    PBR(vec3 color, float r) : base(color), roughness(r) {}
    vec3 base;
    float roughness;

    vec3 sample_ggx(vec3 n, float alpha) const {
        float phi = 2*pi*random_double();
        double u = random_double();
        float slope = alpha*sqrt(u/(1-u));
        vec3 axis = fabs(n.y()) < .99 ? vec3(0,1,0) : vec3(1,0,0);
        vec3 x = unit_vector(cross(axis,n));
        vec3 y = cross(n,x);
        return unit_vector(n + slope*(cos(phi)*x + sin(phi)*y));
    }

    float smith(float cosine, float alpha) const {
        float c2 = cosine*cosine;
        return 2*cosine/(cosine + sqrt(c2 + alpha*alpha*(1-c2)));
    }

    bool scatter(const ray& in, const hit_record& rec, vec3& attenuation, ray& scattered) const {
        vec3 n = unit_vector(rec.normal);
        vec3 v = -unit_vector(in.direction());
        float nv = dot(n,v);
        if (nv <= 0) return false;
        float alpha = roughness*roughness;
        vec3 h = sample_ggx(n,alpha);
        float vh = dot(v,h);
        vec3 l = reflect(-v,h);
        float nl = dot(n,l);
        if (vh <= 0 || nl <= 0) return false;

        vec3 f = base + (vec3(1,1,1)-base)*pow(1-ffmin(vh,1),5);
        float g = smith(nv,alpha)*smith(nl,alpha);
        // Sampling h with D(h) * dot(n,h) cancels D in the BRDF.
        attenuation = f * (g*vh/(nv*dot(n,h)));
        scattered = ray(rec.p,l,in.time());
        return true;
    }
};
