#pragma once
#include "vec3.h"

float light_angle = 0;

float softbox(vec3 d, vec3 axis, float width, float height) {
    vec3 z = unit_vector(axis);
    vec3 x = unit_vector(cross(vec3(0,1,0), z));
    vec3 y = cross(z, x);
    float depth = dot(z,d);
    if (depth <= 0) return 0;
    float u = dot(x,d) / (depth*width);
    float v = dot(y,d) / (depth*height);
    float edge = ffmax(fabs(u), fabs(v));
    return ffmax(0, ffmin(1, (1-edge)*7));
}

vec3 studio(vec3 d, bool background) {
    if (background) {
        float halo = exp(-12*(d.x()*d.x() + d.y()*d.y()));
        return vec3(.003,.005,.016) + halo*vec3(.055,.082,.15);
    }
    float a = light_angle * pi/180;
    d = vec3(cos(a)*d.x()+sin(a)*d.z(), d.y(), -sin(a)*d.x()+cos(a)*d.z());
    float sky = .5f + .5f*d.y();
    vec3 col = vec3(.009,.012,.03) + sky*sky*vec3(.15,.19,.27);
    col += vec3(.18,.48,1)*pow(ffmax(0, -d.x()), 3);
    col += vec3(1,.22,.055)*pow(ffmax(0, d.x()), 4);
    col += vec3(3,4,6)*softbox(d, vec3(-.4,1,.35), 1.6,.27);
    col += vec3(.15,2,4)*softbox(d, vec3(-1,.1,-.6), .22,1.7);
    col += vec3(5,1.9,.65)*softbox(d, vec3(1,.1,-.3), .35,2);
    col += vec3(2.3,2.2,2)*softbox(d, vec3(.2,-1,-.7), 2,.10);
    return col;
}
