#pragma once
#include "material.h"

class Isotropic : public Material {
public:
    Isotropic(vec3 c) : albedo(c) {}
    bool scatter(const ray& r, const hit_record& rec, vec3& attenuation, ray& scattered) const {
        scattered = ray(rec.p, random_in_unit_sphere(), r.time());
        attenuation = albedo;
        return true;
    }
    vec3 albedo;
};

class ConstantMedium : public Hitable {
public:
    ConstantMedium(Hitable* shape, float d, vec3 color)
        : boundary(shape), density(d), phase(new Isotropic(color)) {}

    bool bounding_box(float t0, float t1, aabb& box) const {
        return boundary->bounding_box(t0, t1, box);
    }

    bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
        hit_record entry, exit;
        if (!boundary->hit(r, -FLT_MAX, FLT_MAX, entry)) return false;
        if (!boundary->hit(r, entry.t + .0001f, FLT_MAX, exit)) return false;
        float start = ffmax(tmin, entry.t);
        float end = ffmin(tmax, exit.t);
        if (start >= end) return false;

        float distance = -log(1 - random_double()) / density;
        float t = start + distance / r.direction().length();
        if (t >= end) return false;
        rec.t = t;
        rec.p = r.point_at_parameter(t);
        rec.normal = vec3(1,0,0);
        rec.u = rec.v = 0;
        rec.mat_ptr = phase;
        return true;
    }

    Hitable* boundary;
    float density;
    Material* phase;
};
