#pragma once
#include "hitable.h"

class Triangle : public Hitable {
public:
    Triangle(vec3 a, vec3 b, vec3 c, Material* m)
        : origin(a), e1(b-a), e2(c-a), mat(m) {
        na = nb = nc = unit_vector(cross(e1, e2));
        vec3 lo, hi;
        for (int i=0; i<3; i++) {
            lo[i] = ffmin(a[i], ffmin(b[i], c[i])) - .0001f;
            hi[i] = ffmax(a[i], ffmax(b[i], c[i])) + .0001f;
        }
        bounds = aabb(lo, hi);
    }

    Triangle(vec3 a, vec3 b, vec3 c, Material* m, vec3 n0, vec3 n1, vec3 n2)
        : Triangle(a,b,c,m) {
        na = n0;
        nb = n1;
        nc = n2;
    }

    bool bounding_box(float, float, aabb& box) const {
        box = bounds;
        return true;
    }

    bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
        vec3 p = cross(r.direction(), e2);
        float det = dot(e1, p);
        if (fabs(det) < 1e-8f) return false;
        vec3 s = r.origin() - origin;
        float u = dot(s, p) / det;
        if (u < 0 || u > 1) return false;
        vec3 q = cross(s, e1);
        float v = dot(r.direction(), q) / det;
        if (v < 0 || u+v > 1) return false;
        float t = dot(e2, q) / det;
        if (t <= tmin || t >= tmax) return false;
        rec.t = t;
        rec.p = r.point_at_parameter(t);
        rec.u = u;
        rec.v = v;
        rec.normal = unit_vector((1-u-v)*na + u*nb + v*nc);
        rec.mat_ptr = mat;
        return true;
    }

    vec3 origin, e1, e2, na, nb, nc;
    Material* mat;
    aabb bounds;
};
