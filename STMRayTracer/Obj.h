#pragma once
#include <memory>
#include <sstream>
#include <vector>
#include "Triangle.h"

struct ObjIndex {
    int vertex, normal;
};

int obj_index(const char* text, int count) {
    int i = atoi(text);
    return i < 0 ? count+i : i-1;
}

struct ObjMesh : public Hitable {
    std::vector<Triangle> triangles;
    std::unique_ptr<bvh_node> root;

    bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
        if (!root->hit(r,tmin,tmax,rec)) return false;
        if (dot(rec.normal,r.direction()) > 0) rec.normal = -rec.normal;
        return true;
    }
    bool bounding_box(float a, float b, aabb& bounds) const {
        return root->bounding_box(a,b,bounds);
    }
};

std::unique_ptr<ObjMesh> load_obj(const char* path, Material* material) {
    size_t size;
    char* data = (char*)SDL_LoadFile(path,&size);
    if (!data) return nullptr;
    std::istringstream file(std::string(data,size));
    SDL_free(data);

    std::vector<vec3> vertices, normals;
    std::vector<ObjIndex> indices;
    std::string line, tag, token;
    while (std::getline(file,line)) {
        std::istringstream row(line);
        if (!(row >> tag)) continue;
        if (tag == "v") {
            vec3 p;
            if (row >> p) vertices.push_back(p);
        } else if (tag == "vn") {
            vec3 n;
            if (row >> n) normals.push_back(unit_vector(n));
        } else if (tag == "f") {
            std::vector<ObjIndex> face;
            while (row >> token && token[0] != '#') {
                int v = obj_index(token.c_str(),vertices.size());
                if (v < 0 || v >= int(vertices.size())) return nullptr;
                int n = -1;
                size_t slash = token.rfind('/');
                if (slash != token.find('/') && slash+1 < token.size()) {
                    n = obj_index(token.c_str()+slash+1,normals.size());
                    if (n < 0 || n >= int(normals.size())) return nullptr;
                }
                face.push_back({v,n});
            }
            for (size_t i=2; i<face.size(); i++) {
                indices.push_back(face[0]);
                indices.push_back(face[i-1]);
                indices.push_back(face[i]);
            }
        }
    }
    if (indices.empty()) return nullptr;

    vec3 lo = vertices[indices[0].vertex], hi = lo;
    for (ObjIndex corner : indices) {
        int i = corner.vertex;
        for (int k=0; k<3; k++) {
            lo[k] = ffmin(lo[k],vertices[i][k]);
            hi[k] = ffmax(hi[k],vertices[i][k]);
        }
    }
    vec3 center = (lo+hi)*.5f;
    vec3 extent = hi-lo;
    float scale = 2/ffmax(extent.x(),ffmax(extent.y(),extent.z()));
    for (vec3& p : vertices) p = (p-center)*scale;

    auto mesh = std::make_unique<ObjMesh>();
    mesh->triangles.reserve(indices.size()/3);
    for (size_t i=0; i<indices.size(); i+=3) {
        ObjIndex a = indices[i], b = indices[i+1], c = indices[i+2];
        vec3 p = vertices[a.vertex], q = vertices[b.vertex], r = vertices[c.vertex];
        if (a.normal >= 0 && b.normal >= 0 && c.normal >= 0)
            mesh->triangles.emplace_back(p,q,r,material,normals[a.normal],normals[b.normal],normals[c.normal]);
        else
            mesh->triangles.emplace_back(p,q,r,material);
    }
    std::vector<Hitable*> faces;
    for (Triangle& tri : mesh->triangles) faces.push_back(&tri);
    mesh->root = std::make_unique<bvh_node>(faces.data(),faces.size(),0,1);
    return mesh;
}
