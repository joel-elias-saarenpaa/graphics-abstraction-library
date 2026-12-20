# Graphics Abstraction Library

## Description

- KAMK-course project
- Abstraction API over complex graphics backends (Vulkan) and a few example projects using it
- Similar to [bgfx](https://github.com/bkaradzic/bgfx), [Sokol](https://github.com/floooh/sokol) and [SDL3 GPU](https://wiki.libsdl.org/SDL3/CategoryGPU)
- Goal was to enable: "write once, publish everywhere" -kind of development for graphics rendering
- Currently only supports Vulkan, but other API's were taken into account while developing the API

## Tools 

- C++
- CMake
- Git
- Vulkan (backend)

## Problems, Solutions, and Lessons Learned

- Each backend needs different kinds of shaders
- Different backends support different rendering features
- Going by the lowest/worst backend enables the widest support range for different platforms, but is also the worst/slowest implementation
- Writing a declarative API vs ... (TODO: Explain API design decisions etc.)
- Hardware limitations...

## LLM Disclosure

LLM's were used as a secondary tool for research, debugging and learning. I worked through each problem step by step, thinking about library API design.

## Coursework

### Custom Shader Compiler Tool

<img width="947" height="1121" alt="image" src="https://github.com/user-attachments/assets/3503c81b-900a-4d2b-8160-9f4833d8d8c1" />

### Hello Triangle

https://github.com/user-attachments/assets/3ae17d44-eee6-4207-acc0-68bdd4a60e0d

### Post-processing

https://github.com/user-attachments/assets/a559ee09-40b5-4b60-b310-c45e958a0fa9

### Compute-shaders

https://github.com/user-attachments/assets/7aade774-6816-4064-9c42-471ea09f7e4f

### Raymarch Demo

https://github.com/user-attachments/assets/17dd7a89-b703-4ab2-b596-dea6bed3908f

