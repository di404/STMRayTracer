# STMRayTracer

A little CPU ray tracer in C++14.

- Progressive rendering on multiple CPU threads
- PBR materials, HDRI lighting, depth of field and motion blur
- OBJ import and JSON scene files

Build with CMake 3.14+ and the SDL2 development package.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

Run `./build/STMRayTracer` or `build\Release\STMRayTracer.exe` with Visual Studio.

Drop an OBJ or JSON file into the window. Right-click a pixel to follow a ray.

![PBR materials](screenshots/materials.png)
![Depth of field](screenshots/depth-of-field.png)
![Ray path](screenshots/path.png)
