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

bool is_scene(const char* path) {
    const char* ext = path ? SDL_strrchr(path,'.') : nullptr;
    return ext && !SDL_strcasecmp(ext,".json");
}

bool load_scene(const char* path, Scene& s, int& id, int& samples) {
    size_t size;
    char* data = (char*)SDL_LoadFile(path,&size);
    if (!data) return false;
    std::string text(data,size);
    SDL_free(data);
    try {
        json j = json::parse(text);
        int next = 0;
        while (next < IM_ARRAYSIZE(names) && j.at("scene") != names[next]) next++;
        if (next == IM_ARRAYSIZE(names)) return false;
        const auto& c = j.at("camera");
        Scene loaded = {nullptr,c.at("eye").get<vec3>(),c.at("target").get<vec3>(),
            c.at("fov"),c.at("focus"),c.value("aperture",0.f),c.value("shutter",0.f)};
        int count = j.value("samples",100);
        float rotation = j.value("rotation",20.f);
        PBR material = next == 10 ? pottery : sample_ball;
        if (next >= 8) {
            auto& p = j.at("material");
            material = PBR(p.at("base").get<vec3>(),p.at("roughness"),p.at("metallic"));
        }
        if (next == 10) {
            string file = j.value("obj",string());
            if (!file.empty() && file.find_first_of("/\\") != 0 && file.find(':') == string::npos)
                file = string(path).substr(0,string(path).find_last_of("/\\")+1) + file;
            auto mesh = file.empty() ? nullptr : load_obj(file.c_str(),&pottery);
            if (!file.empty() && !mesh) return false;
            pottery = material;
            model_path = file;
            model = std::move(mesh);
        }
        if (next == 7) {
            auto& film = j.at("film");
            chrome.thickness = film.at("thickness");
            chrome.fuzz = film.at("fuzz");
        }
        if (next == 8 || next == 9) {
            sample_ball = material;
            for (auto* ball : swatches)
                if (ball) ball->base = sample_ball.base;
        }
        if (next >= 7) light_angle = rotation;
        loaded.world = get_scene(next).world;
        s = loaded;
        id = next;
        samples = count;
        return true;
    } catch (const json::exception& e) {
        fprintf(stderr,"%s\n",e.what());
        return false;
    }
}
