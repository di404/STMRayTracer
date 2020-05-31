#include<iostream>

#include <SDL.h>
#include <GL/gl3w.h>
#include "imgui.h"
#include "imgui_impl_sdl.h"
#include "imgui_impl_opengl3.h"

#include <vector>
#include <chrono>
#include <thread>
#include <atomic>
#include<stdlib.h>
#include"vec3.h"
#include"ray.h"
#include"float.h"
#include"camera.h"
#include"svpng.inc"
#include"hitable_list.h"
#include"sphere.h"
#include"material.h"
#include"Rect.h"
//#include"AABB.h"
#include"Texture.h"
#include"Box.h"
#include "Medium.h"
#include "Knot.h"
#include "Studio.h"
#include "PBR.h"
#include "Obj.h"
#include "Path.h"


using namespace std;


bool use_sky = false, use_studio = false;
const float max_distance = 100000;

SDL_Window* window;
SDL_GLContext context;
GLuint image;

const int texWidth = 500;
const int texHeight = 500;

vec3 accumulation[texWidth * texHeight];
uint8_t pixels[texWidth * texHeight * 4];


bool save_picture(const char* path) {
    FILE* fp = fopen(path, "wb");
    if (!fp) return false;
    svpng(fp, texWidth, texHeight, pixels, 1);
    return fclose(fp) == 0;
}



vec3 random_in_sphere() {
    vec3 p;
    do {
        p = 2.0 * vec3(random_double(), random_double(), random_double()) - vec3(1, 1, 1);
    } while (p.squared_length() > 1.0);
    return p;
}

vec3 color(const ray& r, Hitable* world, int depth, RayPath* path = nullptr) {
    hit_record rec;
    if (world->hit(r, 0.001, max_distance, rec)) {
        if (path) path->record(rec);
        // 散射后的光线
        ray scattered;
        // 衰减
        vec3 attenuation;
        // 记录自发光的颜色
        vec3 emitted = rec.mat_ptr->emitted(rec.u, rec.v, rec.p);
        if (depth < 50 && rec.mat_ptr->scatter(r, rec, attenuation, scattered)) {
            // 递归 衰减
            return emitted + attenuation * color(scattered, world, depth + 1, path);
        }
        else
        {
            if (path) path->end = depth == 50 ? "Limit" :
                (emitted.squared_length() > 0 ? "Light" : "Stopped");
            return emitted;
        }
    }
    //if (world->hit(r, 0.0, max_distance, rec)) {
    //    vec3 target = rec.p + rec.normal + random_in_sphere();
    //    return 0.5 * color(ray(rec.p, target - rec.p), world );
    //}
    else {
        if (path) {
            path->end = use_studio ? "HDRI" : (use_sky ? "Sky" : "Miss");
            path->escape = unit_vector(r.direction());
        }
        if (use_studio) return studio.sample(unit_vector(r.direction()));
        if (!use_sky) return vec3(0,0,0);
        vec3 unit_dir = unit_vector(r.direction());
        float t = 0.5 * (unit_dir.y() + 1.0);
        return(1.0 - t) * vec3(1.0, 1.0, 1.0) + t * vec3(0.5, 0.7, 1.0);
    }
}

float hit_sphere(const vec3& center, float radius, const ray& r) {
    vec3 oc = r.origin() - center;
    float a = dot(r.direction(), r.direction());
    float b = 2.0 * dot(oc, r.direction());
    float c = dot(oc, oc) - radius * radius;

    float discriminant = b * b - 4 * a * c;
    if (discriminant < 0) return -1;
    else return (-b - sqrt(discriminant)) / (2.0 * a);

}

static bool quit(const SDL_Event& event)
{
    return event.type == SDL_QUIT ||
        (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE);
}

void init_window() {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    window = SDL_CreateWindow("STMRayTracer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        700, 700, SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI);
    context = SDL_GL_CreateContext(window);
    SDL_GL_SetSwapInterval(1);
    gl3wInit();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplSDL2_InitForOpenGL(window, context);
    ImGui_ImplOpenGL3_Init("#version 150");
    glGenTextures(1, &image);
    glBindTexture(GL_TEXTURE_2D, image);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texWidth, texHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}

RayPath path;

bool update(const Camera& cam, const char* capture = nullptr) {
    glBindTexture(GL_TEXTURE_2D, image);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, texWidth, texHeight, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    ImGui::GetBackgroundDrawList()->AddImage((ImTextureID)(intptr_t)image,
        ImVec2(0,0), ImGui::GetIO().DisplaySize);
    if (path.end) draw_path(path,cam);
    ImGui::Render();
    int w, h;
    SDL_GL_GetDrawableSize(window, &w, &h);
    glViewport(0,0,w,h);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    if (capture) {
        vector<uint8_t> rgba(w*h*4);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
        for (int y=0; y<h/2; ++y)
            swap_ranges(rgba.begin()+y*w*4,rgba.begin()+(y+1)*w*4,rgba.begin()+(h-1-y)*w*4);
        FILE* fp = fopen(capture,"wb");
        if (!fp) return false;
        svpng(fp,w,h,rgba.data(),1);
        return fclose(fp) == 0;
    }
    SDL_GL_SwapWindow(window);
    return true;
}

Hitable* random_scene() {
    start_sample(5);
    Hitable* list[500];
    int i = 0;
    list[i++] = new sphere(vec3(0,-1000,0),1000,
        new Lambertian(new constant_texture(vec3(.48,.48,.48))));
    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            vec3 center(a + .85*random_double(), .2, b + .85*random_double());
            if (fabs(center.z()) < 1.2 && fabs(center.x()) < 3.6) continue;
            double m = random_double();
            Material* mat;
            if (m < .65) {
                vec3 c(random_double(), random_double(), random_double());
                mat = new Lambertian(new constant_texture(c*c));
            } else if (m < .9) {
                mat = new Metal(vec3(.7,.72,.75), .3*random_double());
            } else mat = new Dielectric(1.5);
            list[i++] = new sphere(center, .2, mat);
        }
    }
    list[i++] = new sphere(vec3(0,1,0), 1, new Dielectric(1.5));
    list[i++] = new sphere(vec3(-2.4,1,0), 1, new Lambertian(new constant_texture(vec3(.55,.13,.05))));
    list[i++] = new sphere(vec3(2.4,1,0), 1, new Metal(vec3(.9,.66,.32), .06));
    return new bvh_node(list, i, 0, 1);
}

Hitable* cornell_box(bool boxes, bool smoke) {
    Hitable** list = new Hitable * [8];
    int i = 0;
    Material* red = new Lambertian(new constant_texture(vec3(0.65, 0.05, 0.05)));
    Material* white = new Lambertian(new constant_texture(vec3(0.73, 0.73, 0.73)));
    Material* green = new Lambertian(new constant_texture(vec3(0.12, 0.45, 0.15)));
    Material* light = new DiffuseLight(new constant_texture(smoke ? vec3(7,7,7) : vec3(15,15,15)));
    
    Material* gloss = new Dielectric(0.75f);
    Material* gloss2 = new Dielectric(1.5f);

    Material* gold = new Metal(vec3(0.8, 0.6, 0.2), 0.75f);
    Material* silver = new Metal(vec3(0.8, 0.8, 0.8), 0.35f);
    Material* iron = new Metal(vec3(0.8, 0.8, 0.8),0.1f);

    //Material* g
    list[i++] = new flip_normals(new yz_rect(0, 555, 0, 555, 555, green));
    list[i++] = new yz_rect(0, 555, 0, 555, 0, red);
    if (smoke) list[i++] = new xz_rect(113,443,127,432,554,light);
    else list[i++] = new xz_rect(213, 343, 227, 332, 554, light);
    list[i++] = new flip_normals(new xz_rect(0, 555, 0, 555, 555, white));
    list[i++] = new xz_rect(0, 555, 0, 555, 0, white);
    list[i++] = new flip_normals(new xy_rect(0, 555, 0, 555, 555, white));
    //list[i++] = new xy_rect(0, 555, 0, 955, 0, red);

    if (boxes || smoke) {
        Hitable* short_box = new translate(new rotate_y(new Box(vec3(0, 0, 0), vec3(165, 165, 165), white), -18), vec3(130, 0, 65));
        Hitable* tall_box = new translate(new rotate_y(new Box(vec3(0, 0, 0), vec3(165, 330, 165), white), 15), vec3(265, 0, 295));
        if (smoke) {
            short_box = new ConstantMedium(short_box, .01f, vec3(1,1,1));
            tall_box = new ConstantMedium(tall_box, .01f, vec3(0,0,0));
        }
        list[i++] = short_box;
        list[i++] = tall_box;
    } else {
        list[i++] = new sphere(vec3(150, 90, 150), 90, gloss2);
        list[i++] = new sphere(vec3(350, 130, 350), 130, iron);
    }
    return new HitableList(list, i);
}
Hitable* balls(bool moving) {
    Hitable** list = new Hitable*[4];
    list[0] = new sphere(vec3(0,-1000,0), 1000, new Lambertian(
        new checker_texture(new constant_texture(vec3(.18,.26,.15)), new constant_texture(vec3(.8,.8,.7)))));
    sphere* gold = new sphere(vec3(-1.55, .75, 1.6), .75, new Metal(vec3(.86,.56,.25), .08));
    if (moving) gold->velocity = vec3(0, 1.1, 0);
    list[1] = gold;
    list[2] = new sphere(vec3(0, 1, 0), 1, new Dielectric(1.5));
    list[3] = new sphere(vec3(1.8, 1.2, -2), 1.2, new Lambertian(new noise_texture(3)));
    return new HitableList(list, 4);
}

Hitable* earth() {
    char* base = SDL_GetBasePath();
    string path = string(base) + "earth.jpg";
    SDL_free(base);
    return new sphere(vec3(0,1,0), 1, new Lambertian(new image_texture(path.c_str())));
}

PBR sample_ball(vec3(.93,.21,.065), .24f, .85f);
PBR* swatches[25];

Hitable* material_balls() {
    Hitable* list[25];
    int count = 0;
    for (int row=0; row<5; row++) {
        for (int col=0; col<5; col++) {
            swatches[count] = new PBR(sample_ball.base, col/4.f, row/4.f);
            vec3 center((col-2)*2.25, (2-row)*2.25, 0);
            list[count] = new sphere(center,1,swatches[count]);
            count++;
        }
    }
    return new bvh_node(list,count,0,1);
}

struct Scene {
    Hitable* world = nullptr;
    vec3 eye, target;
    float fov, focus, aperture, shutter;

    void orbit(float dx, float dy) {
        vec3 offset = eye-target;
        float radius = offset.length();
        float yaw = atan2(offset.x(),offset.z()) + dx;
        float pitch = asin(offset.y()/radius) + dy;
        pitch = ffmax(-1.5f,ffmin(1.5f,pitch));
        eye = target + radius*vec3(sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch));
    }

    Camera camera() const {
        Camera cam(eye, target, vec3(0,1,0), fov, float(texWidth)/texHeight, aperture, focus);
        cam.shutter = shutter;
        return cam;
    }
};

PBR pottery(vec3(.085,.36,.39), .22f, .35f);
unique_ptr<ObjMesh> model;
string model_path;

Scene get_scene(int id) {
    if (id < 0 || id > 10) id = 0;
    static Scene scenes[11];
    Scene& scene = scenes[id];
    use_studio = id >= 7;
    use_sky = (id >= 2 && id <= 5) || use_studio;
    if (use_studio && !studio.data) {
        char* base = SDL_GetBasePath();
        studio.load((string(base) + "photo_studio_01_1k.hdr").c_str());
        SDL_free(base);
    }
    if (id == 10) {
        if (!model) {
            char* base = SDL_GetBasePath();
            model = load_obj((string(base)+"teapot.obj").c_str(), &pottery);
            SDL_free(base);
        }
        return {model.get(), vec3(0,1,4), vec3(0,0,0), 31, sqrt(17.f), 0, 0};
    }
    if (scene.world) return scene;
    if (id == 9)
        scene = {new sphere(vec3(0,0,0),1,&sample_ball), vec3(0,0,4), vec3(0,0,0), 35, 4, 0, 0};
    else if (id == 8)
        scene = {material_balls(), vec3(0,0,22), vec3(0,0,0), 30, 22, 0, 0};
    else if (id == 7)
        scene = {knot(), vec3(0,-.38,12), vec3(0,-.38,0), 37, 12, 0, 0};
    else if (id == 5)
        scene = {random_scene(), vec3(6,2.6,9), vec3(0,.65,0), 36, 11, .12f, 0};
    else if (id == 4)
        scene = {earth(), vec3(0,2,8), vec3(0,1,0), 18, 8, 0, 0};
    else if (id == 2 || id == 3)
        scene = {balls(id == 3), vec3(0,2,8), vec3(0,1,0), 44, 6.4f,
                 id == 2 ? .55f : 0.f, id == 3 ? 1.f : 0.f};
    else
        scene = {cornell_box(id == 1, id == 6), vec3(278,278,-700), vec3(278,278,0), 40, 950, 0, 0};
    return scene;
}

#include "SceneFile.h"

int pass = 0, completed_tiles = 0;
double render_seconds = 0;

void display_pixel(int index, vec3 col) {
    if (use_studio) col = col / (col + vec3(1,1,1));
    for (int c = 0; c < 3; c++)
        pixels[4*index + c] = (unsigned char)(255 * sqrt(ffmin(col[c], 1.0f)));
    pixels[4*index + 3] = 255;
}

const int cpu_threads = std::max(1u, thread::hardware_concurrency());
int threads = cpu_threads;

template<class Job>
void run_workers(Job job) {
    vector<thread> workers;
    for (int i=1; i<threads; i++) workers.emplace_back(job);
    job();
    for (auto& worker : workers) worker.join();
}

void preview(Camera& cam, Hitable* world) {
    const int step = 5;
    atomic<int> next(0);
    run_workers([&]() {
        for (int y = next.fetch_add(step); y < texHeight; y = next.fetch_add(step)) {
            for (int x = 0; x < texWidth; x += step) {
                start_sample(y*texWidth + x);
                float u = (x + .5f*step) / texWidth;
                float v = 1 - (y + .5f*step) / texHeight;
                vec3 col = color(cam.get_ray(u,v), world, 0);
                for (int j=y; j<y+step && j<texHeight; ++j)
                    for (int i=x; i<x+step && i<texWidth; ++i)
                        display_pixel(j*texWidth+i, col);
            }
        }
    });
}

vec3 sample_pixel(Camera& cam, Hitable* world, int x, int y, int sample, RayPath* path = nullptr) {
    start_sample((unsigned long long)sample * texWidth * texHeight + y*texWidth + x);
    float u = float(x + random_double()) / texWidth;
    float v = float(texHeight - 1 - y + random_double()) / texHeight;
    ray r = cam.get_ray(u,v);
    if (path) {
        path->hits.clear();
        path->escape = vec3(0,0,0);
    }
    vec3 result = color(r,world,0,path);
    if (path) path->step = path->hits.size();
    return result;
}

void render_row(Camera& cam, Hitable* world, int row, int left, int right) {
    for (int i = left; i < right; i++) {
        int index = texWidth * row + i;
        if (pass == 0) accumulation[index] = vec3(0,0,0);
        accumulation[index] += sample_pixel(cam,world,i,row,pass);
        vec3 col = accumulation[index] / float(pass + 1);
        display_pixel(index, col);
    }
}

int tile_size = 16;

int tile_count() {
    return ((texWidth+tile_size-1)/tile_size) * ((texHeight+tile_size-1)/tile_size);
}

void render_tiles(Camera& cam, Hitable* world, bool interactive) {
    auto start = chrono::steady_clock::now();
    auto deadline = start + chrono::milliseconds(14);
    int columns = (texWidth + tile_size - 1) / tile_size;
    int count = tile_count();
    atomic<int> next(completed_tiles);
    auto render = [&]() {
        do {
            int tile = next++;
            if (tile >= count) break;
            int x = (tile % columns)*tile_size;
            int y = (tile / columns)*tile_size;
            for (int j=y; j<std::min(y+tile_size, texHeight); j++)
                render_row(cam, world, j, x, std::min(x+tile_size, texWidth));
        } while (!interactive || chrono::steady_clock::now() < deadline);
    };
    run_workers(render);
    completed_tiles = next.load();
    if (completed_tiles >= count) {
        completed_tiles = 0;
        pass++;
    }
    render_seconds += chrono::duration<double>(chrono::steady_clock::now() - start).count();
}

void restart() {
    path.end = nullptr;
    pass = completed_tiles = 0;
    render_seconds = 0;
    memset(pixels, 0, sizeof(pixels));
}

int main(int argc, char** argv)
{
    const char* output = argc > 1 ? argv[1] : nullptr;
    const char* scene_file = is_scene(output) ? output : nullptr;
    if (scene_file) output = argc > 2 ? argv[2] : nullptr;
    const char* obj = nullptr;
    const char* ext = output ? SDL_strrchr(output, '.') : nullptr;
    if (ext && !SDL_strcasecmp(ext, ".obj")) {
        obj = output;
        output = nullptr;
    }
    int samples = argc > 3 ? atoi(argv[3]) : 100;
    int id = argc > 2 ? atoi(argv[2]) : (output ? 0 : 10);
    bool show_path = false, write_scene = false;
    for (int i=scene_file ? 3 : 4; i<argc; i++) {
        if (string(argv[i]) == "--threads" && i+1 < argc)
            threads = std::min(cpu_threads, std::max(1, atoi(argv[++i])));
        else if (string(argv[i]) == "--tile" && i+1 < argc)
            tile_size = std::min(texWidth, std::max(1, atoi(argv[++i])));
        else if (string(argv[i]) == "--rotate" && i+1 < argc)
            light_angle = atof(argv[++i]);
        else if (string(argv[i]) == "--save-scene")
            write_scene = true;
        else if (string(argv[i]) == "--ray" && i+2 < argc) {
            path.x = atoi(argv[++i]);
            path.y = atoi(argv[++i]);
            show_path = true;
        }
        else if (string(argv[i]) == "--sample" && i+1 < argc)
            path.sample = atoi(argv[++i])-1;
        else if (string(argv[i]) == "--obj" && i+1 < argc) {
            obj = argv[++i];
        }
        else if (id == 7 && i == 4) chrome.thickness = atof(argv[i]);
    }
    if (obj) {
        model = load_obj(obj, &pottery);
        if (!model) {
            fprintf(stderr, "Cannot load OBJ: %s\n", obj);
            return 1;
        }
        model_path = obj;
        id = 10;
    }
    Scene scene;
    if (scene_file) {
        if (!load_scene(scene_file,scene,id,samples)) return 1;
    } else scene = get_scene(id);
    if (!scene.world) return 1;
    if (write_scene && !save_scene(scene,id,samples)) return 1;
    Camera cam = scene.camera();
    if (output) {
        while (pass < samples) render_tiles(cam, scene.world, false);
        printf("scene %d, %d spp, %d threads, tile %d: %.3f s\n", id, samples, threads, tile_size, render_seconds);
        if (!show_path) return save_picture(output) ? 0 : 1;
    }

    init_window();
    if (show_path) {
        sample_pixel(cam,scene.world,path.x,path.y,path.sample,&path);
        for (auto hit : path.hits) printf("%s -> ",hit.name);
        printf("%s\n",path.end);
    }
    int tile_index = 1;
    bool running = true, visible = true, paused = false;
    Uint32 saved_at = 0;
    bool saved = false;
    const char* message = "";
    auto select_scene = [&](int next) {
        id = next;
        scene = get_scene(id);
        cam = scene.camera();
        restart();
        paused = false;
    };
    auto open_scene = [&](const char* file) {
        saved = load_scene(file,scene,id,samples);
        message = "Scene loaded";
        saved_at = SDL_GetTicks();
        if (!saved) return false;
        cam = scene.camera();
        restart();
        paused = false;
        return true;
    };
    bool save_path = false;
    while (running) {
        bool redraw = false;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (quit(event)) running = false;
            if (event.type == SDL_DROPFILE) {
                if (is_scene(event.drop.file)) {
                    redraw = open_scene(event.drop.file);
                    SDL_free(event.drop.file);
                    continue;
                }
                auto mesh = load_obj(event.drop.file, &pottery);
                if (mesh) {
                    model_path = event.drop.file;
                    model = std::move(mesh);
                    select_scene(10);
                    redraw = true;
                } else {
                    fprintf(stderr, "Cannot load OBJ: %s\n", event.drop.file);
                }
                SDL_free(event.drop.file);
            }
            if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_h)
                visible = !visible;
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame(window);
        ImGui::NewFrame();

        ImGuiIO& io = ImGui::GetIO();
        bool orbit = (id == 7 || id == 10) && !io.WantCaptureMouse && ImGui::IsMouseDragging(0);
        if (orbit) {
            scene.orbit(-io.MouseDelta.x*.01f, io.MouseDelta.y*.01f);
            cam = scene.camera();
            restart();
            paused = false;
        }
        if (!io.WantCaptureMouse && ImGui::IsMouseDown(1) &&
            ImGui::IsMouseHoveringRect(ImVec2(0,0),io.DisplaySize,false)) {
            int x = int(io.MousePos.x*texWidth/io.DisplaySize.x);
            int y = int(io.MousePos.y*texHeight/io.DisplaySize.y);
            if (!path.end || x != path.x || y != path.y) {
                if (!path.end) path.sample = 0;
                path.x = x;
                path.y = y;
                sample_pixel(cam,scene.world,x,y,path.sample,&path);
            }
        }
        if (output) return update(cam,output) ? 0 : 1;
        if (save_path) {
            saved = update(cam,"path.png");
            save_path = false;
            saved_at = SDL_GetTicks();
            message = "Saved path.png";
            continue;
        }
        if (visible) {
            ImGui::SetNextWindowPos(ImVec2(12,12), ImGuiCond_Once);
            ImGui::SetNextWindowCollapsed(true, ImGuiCond_Once);
            ImGui::SetNextWindowBgAlpha(.90f);
            if (ImGui::Begin("Render", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::PushItemWidth(152);
                if (ImGui::Combo("Scene", &id, names, IM_ARRAYSIZE(names))) {
                    select_scene(id);
                    redraw = true;
                }
                bool changed = ImGui::SliderFloat("FOV", &scene.fov, 10, 90, "%.1f");
                float range = use_sky ? 1 : 100;
                changed |= ImGui::SliderFloat("Aperture", &scene.aperture, 0, range, "%.2f");
                changed |= ImGui::SliderFloat("Focus", &scene.focus, range, 16*range, "%.1f");
                if ((id == 7 || id == 10) && ImGui::Button("Front")) {
                    scene.eye = get_scene(id).eye;
                    changed = true;
                }
                if (id == 7) {
                    changed |= ImGui::SliderFloat("Film", &chrome.thickness, 0, 900, "%.0f nm");
                    changed |= ImGui::SliderFloat("Fuzz", &chrome.fuzz, 0, .3f, "%.3f");
                }
                if (id == 8 || id == 9) {
                    if (ImGui::ColorEdit3("Base color", sample_ball.base.e)) {
                        for (PBR* m : swatches)
                            if (m) m->base = sample_ball.base;
                        changed = true;
                    }
                }
                if (id == 10) {
                    ImGui::Text("%d triangles", int(model->triangles.size()));
                    changed |= ImGui::ColorEdit3("Base color", pottery.base.e);
                }
                if (id == 9 || id == 10) {
                    PBR& m = id == 10 ? pottery : sample_ball;
                    changed |= ImGui::SliderFloat("Roughness", &m.roughness, 0, 1, "%.2f");
                    changed |= ImGui::SliderFloat("Metallic", &m.metallic, 0, 1, "%.2f");
                }
                if (use_studio)
                    changed |= ImGui::SliderFloat("HDRI", &light_angle, -180, 180, "%.0f deg");
                if (id == 3)
                    changed |= ImGui::SliderFloat("Shutter", &scene.shutter, 0, 1, "%.2f");
                if (changed) {
                    redraw = true;
                    cam = scene.camera();
                    restart();
                    paused = false;
                }
                if (ImGui::SliderInt("Samples", &samples, 1, 500) &&
                    (pass > samples || (pass == samples && completed_tiles))) restart();
                ImGui::SliderInt("Threads", &threads, 1, cpu_threads);
                const char* sizes[] = {"8 x 8", "16 x 16", "32 x 32", "64 x 64"};
                if (ImGui::Combo("Tile", &tile_index, sizes, IM_ARRAYSIZE(sizes))) {
                    tile_size = 8 << tile_index;
                    restart();
                }
                ImGui::Text("Render time  %.2f s", render_seconds);
                char progress[32];
                snprintf(progress, sizeof(progress), "%d / %d spp", pass, samples);
                ImGui::ProgressBar((pass + float(completed_tiles)/tile_count()) / samples, ImVec2(-1,0), progress);
                if (ImGui::Button(paused ? "Resume" : "Pause")) paused = !paused;
                ImGui::SameLine();
                if (ImGui::Button("Restart")) {
                    restart();
                    paused = false;
                }
                ImGui::SameLine();
                if (ImGui::Button("Save PNG")) {
                    saved = save_picture("render.png");
                    message = "Saved render.png";
                    saved_at = SDL_GetTicks();
                }
                if (ImGui::Button("Save scene")) {
                    saved = save_scene(scene,id,samples);
                    message = "Saved scene.json";
                    saved_at = SDL_GetTicks();
                }
                ImGui::SameLine();
                if (ImGui::Button("Load scene")) redraw |= open_scene("scene.json");
                if (path.end) {
                    ImGui::Separator();
                    ImGui::Text("Pixel %d, %d",path.x,path.y);
                    int number = path.sample+1;
                    if (ImGui::SliderInt("Sample",&number,1,samples)) {
                        path.sample = number-1;
                        sample_pixel(cam,scene.world,path.x,path.y,path.sample,&path);
                    }
                    int count = path.hits.size();
                    if (count) {
                        ImGui::SliderInt("Hit",&path.step,1,count);
                        ImGui::Text("%d. %s",path.step,path.hits[path.step-1].name);
                    }
                    if (path.step == count) ImGui::Text("End: %s",path.end);
                    if (ImGui::Button("Clear path")) path.end = nullptr;
                    ImGui::SameLine();
                    save_path = ImGui::Button("Save path");
                }
                if (saved_at && SDL_GetTicks() - saved_at < 2000)
                    ImGui::TextUnformatted(saved ? message : "Failed");
                ImGui::PopItemWidth();
            }
            ImGui::End();
        }
        if (orbit || redraw) {
            preview(cam, scene.world);
            update(cam);
            continue;
        }
        if (!paused && pass < samples)
            render_tiles(cam, scene.world, true);
        update(cam);
        if (paused || pass >= samples) SDL_Delay(20);
    }
    glDeleteTextures(1, &image);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
