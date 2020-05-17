#pragma once
#include <sstream>
#include <vector>
#include "Triangle.h"

Hitable* load_obj(const char* path, Material* material) {
    size_t size;
    char* data = (char*)SDL_LoadFile(path,&size);
    if (!data) return nullptr;
    std::istringstream file(std::string(data,size));
    SDL_free(data);

    std::vector<vec3> vertices;
    std::vector<int> indices;
    std::string line, tag, token;
    while (std::getline(file,line)) {
        std::istringstream row(line);
        if (!(row >> tag)) continue;
        if (tag == "v") {
            vec3 p;
            if (row >> p) vertices.push_back(p);
        } else if (tag == "f") {
            std::vector<int> face;
            while (row >> token && token[0] != '#') {
                int i = atoi(token.c_str());
                i = i < 0 ? int(vertices.size())+i : i-1;
                if (i < 0 || i >= int(vertices.size())) return nullptr;
                face.push_back(i);
            }
            for (size_t i=2; i<face.size(); i++) {
                indices.push_back(face[0]);
                indices.push_back(face[i-1]);
                indices.push_back(face[i]);
            }
        }
    }
    if (indices.empty()) return nullptr;

    vec3 lo = vertices[indices[0]], hi = lo;
    for (int i : indices) {
        for (int k=0; k<3; k++) {
            lo[k] = ffmin(lo[k],vertices[i][k]);
            hi[k] = ffmax(hi[k],vertices[i][k]);
        }
    }
    vec3 center = (lo+hi)*.5f;
    vec3 extent = hi-lo;
    float scale = 2/ffmax(extent.x(),ffmax(extent.y(),extent.z()));
    for (vec3& p : vertices) p = (p-center)*scale;

    std::vector<Hitable*> faces;
    for (size_t i=0; i<indices.size(); i+=3) {
        faces.push_back(new Triangle(vertices[indices[i]], vertices[indices[i+1]],
                                     vertices[indices[i+2]], material));
    }
    return new bvh_node(faces.data(),faces.size(),0,1);
}
