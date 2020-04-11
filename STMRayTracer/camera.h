#ifndef CAMERAH
#define CAMERAH

#include"ray.h"


double random_double();

class Camera{
    public:
        Camera(vec3 lookfrom, vec3 lookat, vec3 vup, float fov, float aspect,
               float aperture = 0, float focus = 1) {
            lens_radius = aperture / 2;
            float theta = fov * pi / 180;
            float half_height = tan(theta / 2);
            float half_width = aspect * half_height;
            origin = lookfrom;

            w = unit_vector(lookfrom - lookat);
            u = unit_vector(cross(vup, w));
            v = cross(w, u);

            horizontal = 2 * half_width * focus * u;
            vertical = 2 * half_height * focus * v;
            lower_left_corner = origin - horizontal/2 - vertical/2 - focus*w;
        }

        ray get_ray(float s, float t) {
            vec3 offset(0,0,0);
            if (lens_radius > 0) {
                vec3 p;
                do {
                    p = vec3(2*random_double()-1, 2*random_double()-1, 0);
                } while (p.squared_length() >= 1);
                offset = lens_radius * (p.x()*u + p.y()*v);
            }
            float time = shutter > 0 ? shutter * random_double() : 0;
            return ray(origin + offset, lower_left_corner + s*horizontal + t*vertical - origin - offset, time);
        }

        float shutter = 0;
        float lens_radius;
        vec3 u, v, w;
        vec3 lower_left_corner;
        vec3 origin;
        vec3 horizontal;
        vec3 vertical;
};

#endif