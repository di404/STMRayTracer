#ifndef SPHEREH
#define SPHEREH

#include "hitable.h"
#include "vec3.h"


class sphere:public Hitable{
    public:
        sphere(){}
        sphere(vec3 center, float radius, Material *m):center(center),radius(radius),mat_ptr(m){}
        bool bounding_box(float t0, float t1, aabb& box) const;
        virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec)const;
        vec3 center;
        vec3 velocity = vec3(0,0,0);
        vec3 position(float time) const { return center + time*velocity; }
        float radius;
        Material* mat_ptr;
};
bool sphere::bounding_box(float t0, float t1, aabb& box) const {
    vec3 size(radius,radius,radius);
    box = surrounding_box(aabb(position(t0)-size, position(t0)+size),
                          aabb(position(t1)-size, position(t1)+size));
    return true;
}
bool sphere::hit(const ray& r, float t_min, float t_max, hit_record& rec)const{
    vec3 center = position(r.time());
    vec3 oc = r.origin() - center;
    float a = dot(r.direction(), r.direction());
    float b = dot(oc, r.direction());
    float c = dot(oc,oc) - radius*radius;
    float discriminant = b*b -a*c;
    if (discriminant <= 0) return false;
    float root = sqrt(discriminant);
    float t = (-b - root) / a;
    if (t <= t_min || t >= t_max) {
        t = (-b + root) / a;
        if (t <= t_min || t >= t_max) return false;
    }
    rec.t = t;
    rec.p = r.point_at_parameter(t);
    rec.normal = (rec.p - center) / radius;
    rec.u = 0.5f - atan2(rec.normal.z(), rec.normal.x()) / (2*pi);
    rec.v = 0.5f + asin(ffmax(-1, ffmin(1, rec.normal.y()))) / pi;
    rec.mat_ptr = mat_ptr;
    return true;
}
#endif
