#pragma once
//std lib
#include <math.h>

//SDL libs
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>

//sve lib
#include "sve_types.hpp"
#include "sve_vector.hpp"

void DrawTriangleWire (SDL_Renderer *renderer, triangle tri, vec3d color);
void FillTriangle (SDL_Renderer *renderer, triangle tri, vec3d color);
int Triangle_ClipAgainstPlane(vec3d plane_p, vec3d plane_n, triangle &in_tri, triangle &out_tri1, triangle &out_tri2, bool debug);
