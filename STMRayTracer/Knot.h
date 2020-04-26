#pragma once
#include "Triangle.h"
#include "material.h"

vec3 trefoil(float t) {
    return vec3(sin(t) + 2*sin(2*t), cos(t) - 2*cos(2*t), -sin(3*t));
}

Hitable* knot() {
    const int rings = 240, sides = 32;
    vec3 normals[rings][sides];
    vec3 points[rings][sides];
    for (int i=0; i<rings; i++) {
        float t = 2*pi*i/rings;
        vec3 tangent = unit_vector(trefoil(t+.001f) - trefoil(t-.001f));
        vec3 u = unit_vector(cross(tangent, vec3(0,0,1)));
        vec3 v = cross(tangent, u);
        for (int j=0; j<sides; j++) {
            float angle = 2*pi*j/sides;
            vec3 n = cos(angle)*u + sin(angle)*v;
            normals[i][j] = n;
            points[i][j] = trefoil(t) + .52f*n;
        }
    }
    Material* chrome = new Metal(vec3(.84,.89,.97), 0);
    std::vector<Hitable*> faces;
    for (int i=0; i<rings; i++) {
        int k = (i+1)%rings;
        for (int j=0; j<sides; j++) {
            int l = (j+1)%sides;
            faces.push_back(new Triangle(points[i][j], points[i][l], points[k][j], chrome,
                normals[i][j], normals[i][l], normals[k][j]));
            faces.push_back(new Triangle(points[i][l], points[k][l], points[k][j], chrome,
                normals[i][l], normals[k][l], normals[k][j]));
        }
    }
    return new bvh_node(faces.data(), faces.size(), 0, 1);
}
