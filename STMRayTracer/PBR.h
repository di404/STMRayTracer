#pragma once
#include "material.h"
#include "Studio.h"

class PBR : public Material {
public:
    PBR(vec3 color, float r, float m) : base(color), roughness(r), metallic(m) {}
    vec3 base;
    float roughness, metallic;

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

    vec3 fresnel(float cosine) const {
        vec3 f0 = (1-metallic)*vec3(.04,.04,.04) + metallic*base;
        return f0 + (vec3(1,1,1)-f0)*pow(1-ffmin(cosine,1),5);
    }

    bool scatter(const ray& in, const hit_record& rec, vec3& attenuation, ray& scattered) const {
        vec3 n = unit_vector(rec.normal);
        vec3 v = -unit_vector(in.direction());
        float nv = dot(n,v);
        if (nv <= 0) return false;
        float specular = .25f + .75f*metallic;
        bool gloss = random_double() < specular;
        float alpha = roughness*roughness;
        float env = studio.data ? (gloss ? .5f*roughness : .5f) : 0;
        vec3 l;
        if (random_double() < env)
            l = studio.direction();
        else if (gloss)
            l = reflect(-v,sample_ggx(n,alpha));
        else
            l = unit_vector(n + unit_vector(random_in_unit_sphere()));

        float nl = dot(n,l);
        if (nl <= 0) return false;
        scattered = ray(rec.p,l,in.time());
        if (gloss && roughness == 0) {
            attenuation = fresnel(nv)/specular;
            return true;
        }

        vec3 h = unit_vector(v+l);
        float vh = dot(v,h);
        vec3 f = fresnel(vh);
        float light_pdf = env > 0 ? studio.pdf(l) : 0;
        if (gloss) {
            float nh = ffmin(1,dot(n,h));
            float k = (1-nh*nh) + alpha*alpha*nh*nh;
            float d = alpha*alpha/(pi*k*k);
            float g = smith(nv,alpha)*smith(nl,alpha);
            float pdf = (1-env)*d*nh/(4*vh) + env*light_pdf;
            attenuation = f * (d*g/(4*nv*pdf*specular));
        } else {
            float cosine_pdf = nl/pi;
            float pdf = (1-env)*cosine_pdf + env*light_pdf;
            vec3 diffuse = (vec3(1,1,1)-f)*base*(1-metallic);
            attenuation = diffuse * (cosine_pdf/(pdf*(1-specular)));
        }
        return true;
    }
};
