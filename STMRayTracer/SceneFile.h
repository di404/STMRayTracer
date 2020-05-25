#pragma once
#include <nlohmann/json.hpp>
#include <fstream>

using nlohmann::json;

void to_json(json& j, const vec3& v) {
    j = {v.x(),v.y(),v.z()};
}

void from_json(const json& j, vec3& v) {
    v = vec3(j.at(0),j.at(1),j.at(2));
}

const char* names[] = {"Cornell spheres", "Cornell box", "Depth of field",
    "Motion blur", "Earth", "Random spheres", "Cornell smoke", "Trefoil",
    "PBR spheres", "PBR single", "OBJ"};

bool save_scene(const Scene& s, int id, int samples) {
    json j = {{"scene",names[id]}, {"samples",samples},
        {"camera", {{"eye",s.eye}, {"target",s.target}, {"fov",s.fov},
                    {"focus",s.focus}, {"aperture",s.aperture}, {"shutter",s.shutter}}}};
    if (use_studio) j["rotation"] = light_angle;
    if (id == 7) j["film"] = {{"thickness",chrome.thickness},{"fuzz",chrome.fuzz}};
    if (id >= 8) {
        PBR& m = id == 10 ? pottery : sample_ball;
        j["material"] = {{"base",m.base},{"roughness",m.roughness},{"metallic",m.metallic}};
    }
    if (id == 10 && !model_path.empty()) j["obj"] = model_path;
    std::ofstream out("scene.json");
    out << j.dump(2) << std::endl;
    return out.good();
}
