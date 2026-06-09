//std lib
#define SDL_MAIN_USE_CALLBACKS 1
#include <cstddef>
#include <string>
#include <algorithm>
#include <list>

//sdl libs
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_keyboard.h>

//sve lib
#include "sve_types.hpp"
#include "sve_matrix.hpp"
#include "sve_vector.hpp"
#include "sve_renderer.hpp"

const bool *key_states = SDL_GetKeyboardState(nullptr);
const int xres = 800;
const int yres = 600;
const float fAspect = (float)yres/(float)xres;
const float fNear = 0.1f;
const float fFar = 1000.0f;
const float fFov = 60.0f;
float fTheta;
float deltaTime = 0;
float fps = 0;
Uint64 lastCounter = 0;
float fpsUpdateAccumulator = 0.0f;
int fpsFrameCount = 0;

mesh meshCube;
mat4x4 matProj;

vec3d blue = {0,0,1};
vec3d green = {0,1,0};
vec3d white = {1,1,1};
vec3d black = {0,0,0};

vec3d vCamera;
vec3d vLookDir;
float fyaw;
float fpitch;

bool debug = false;
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

////////////////////////////// init app ////////////////////////////// 
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {

  SDL_SetAppMetadata("Example Renderer Primitives", "1.0", "com.example.renderer-primitives");
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }
  if (!SDL_CreateWindowAndRenderer("examples/renderer/primitives", xres, yres, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
    SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }
  SDL_SetRenderLogicalPresentation(renderer, xres, yres, SDL_LOGICAL_PRESENTATION_LETTERBOX);

  /////////////// init engine stuff////////////////////
  meshCube.LoadFromObjectFile("Assets/mountains.obj");
  matProj = Matrix_MakeProjection(fFov, fAspect, fNear, fFar);
  lastCounter = SDL_GetPerformanceCounter();

  return SDL_APP_CONTINUE;
}

////////////////////////////// Quit Event ////////////////////////////// 
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
  if (event->type == SDL_EVENT_QUIT) {
    return SDL_APP_SUCCESS;
  }
  return SDL_APP_CONTINUE;
}

////////////////////////////// main loop //////////////////////////////
SDL_AppResult SDL_AppIterate(void *appstate) {
  Uint64 currentCounter = SDL_GetPerformanceCounter();
  Uint64 counterDelta = currentCounter - lastCounter;
  lastCounter = currentCounter;
  Uint64 counterFrequency = SDL_GetPerformanceFrequency();

  deltaTime = static_cast<float>(counterDelta) / static_cast<float>(counterFrequency);
  fpsUpdateAccumulator += deltaTime;
  fpsFrameCount++;

  if (fpsUpdateAccumulator >= 0.25f) {
    fps = static_cast<float>(fpsFrameCount) / fpsUpdateAccumulator;
    std::string title = "window fps: " + std::to_string(static_cast<int>(fps + 0.5f));
    SDL_SetWindowTitle(window, title.c_str());
    fpsUpdateAccumulator = 0.0f;
    fpsFrameCount = 0;
  }

  mat4x4 matRotZ, matRotX;
  //fTheta += 1.0f * deltaTime;

  matRotZ = Matrix_MakeRotationZ(fTheta);
  matRotX = Matrix_MakeRotationX(fTheta);

  mat4x4 matTrans;
  matTrans = Matrix_MakeTranslation(0.0f, 0.0f, 5.0f);

  mat4x4 matWorld;
  matWorld = Matrix_MakeIdentity();	// Form World Matrix
  matWorld = Matrix_MultiplyMatrix(matRotZ, matRotX); // Transform by rotation
  matWorld = Matrix_MultiplyMatrix(matWorld, matTrans); // Transform by translation

  vec3d vUp = { 0,1,0 };
  vec3d vTarget = { 0,0,1 };
  mat4x4 matCameraRot = Matrix_MakeRotationY(fyaw);
  vLookDir = Matrix_MultiplyVector(matCameraRot, vTarget);
  vTarget = Vector_Add(vCamera, vLookDir);
  mat4x4 matCamera = Matrix_PointAt(vCamera, vTarget, vUp);


  mat4x4 matView = Matrix_QuickInverse(matCamera);
  std::vector<triangle> vecTrianglesToRaster;


  /////////////// input ////////////////////
  vec3d vForward = Vector_Mul(vLookDir, 8.0f * deltaTime);
  if (key_states[SDL_SCANCODE_SPACE]) {
    vCamera.y += 8.0f * deltaTime; // Travel Upward
  }
  if (key_states[SDL_SCANCODE_C]) {
    vCamera.y -= 8.0f * deltaTime; // Travel Upward
  }
  if (key_states[SDL_SCANCODE_W]) {
    vCamera = Vector_Add(vForward, vCamera); // Travel Upward
  }
  if (key_states[SDL_SCANCODE_S]) {
    vCamera = Vector_Sub(vCamera, vForward); // Travel Upward
  }
  if (key_states[SDL_SCANCODE_A]) {
    fyaw -= 2.0f * deltaTime; // Travel Upward
  }
  if (key_states[SDL_SCANCODE_D]) {
    fyaw += 2.0f * deltaTime; // Travel Upward
  }
  if (key_states[SDL_SCANCODE_1]) {
    debug = false;
  }
  if (key_states[SDL_SCANCODE_2]) {
    debug = true;
  }

  // clear to black
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
  SDL_RenderClear(renderer);

  /////////////// Pipeline ///////////////////
  // Draw Triangles
  for (auto tri : meshCube.tris) {
    triangle triProjected, triTransformed, triViewed;

    // multiply traingle by the world matrix
    triTransformed.p[0] = Matrix_MultiplyVector(matWorld, tri.p[0]);
    triTransformed.p[1] = Matrix_MultiplyVector(matWorld, tri.p[1]);
    triTransformed.p[2] = Matrix_MultiplyVector(matWorld, tri.p[2]);

    // Calculate triangle Normal
    vec3d normal, line1, line2;

    // Get lines either side of triangle
    line1 = Vector_Sub(triTransformed.p[1], triTransformed.p[0]);
    line2 = Vector_Sub(triTransformed.p[2], triTransformed.p[0]);

    // Take cross product of lines to get normal to triangle surface
    normal = Vector_CrossProduct(line1, line2);

    // You normally need to normalise a normal!
    normal = Vector_Normalise(normal);

    // Get Ray from triangle to camera
    vec3d vCameraRay = Vector_Sub(triTransformed.p[0], vCamera);

    if (Vector_DotProduct(normal, vCameraRay) < 0.0f) {

      // Illumination
      vec3d light_direction = {0.0f, 0.0f, -1.0f};
      light_direction = Vector_Normalise(light_direction);

      // How "aligned" are light direction and triangle surface normal?
      float dp = std::max(0.1f, Vector_DotProduct(light_direction, normal));

      // set the color brightness
      triTransformed.color.x = triTransformed.color.x * dp;
      triTransformed.color.y = triTransformed.color.y * dp;
      triTransformed.color.z = triTransformed.color.z * dp;
      triProjected.color = triTransformed.color;

      // Convert World Space --> View Space
      triViewed.p[0] = Matrix_MultiplyVector(matView, triTransformed.p[0]);
      triViewed.p[1] = Matrix_MultiplyVector(matView, triTransformed.p[1]);
      triViewed.p[2] = Matrix_MultiplyVector(matView, triTransformed.p[2]);

      int nClippedTriangles = 0;
      triangle clipped[2];
      nClippedTriangles = Triangle_ClipAgainstPlane({0.0f, 0.0f, 0.1f}, {0.0f, 0.0f, 1.0f}, triViewed, clipped[0], clipped[1], debug);

      for (int n = 0; n < nClippedTriangles; n++){
        // project form 3d -> 2d
        triProjected.p[0] = Matrix_MultiplyVector(matProj, clipped[n].p[0]);
        triProjected.p[1] = Matrix_MultiplyVector(matProj, clipped[n].p[1]);
        triProjected.p[2] = Matrix_MultiplyVector(matProj, clipped[n].p[2]);

        //normalize projection isometric effect if turned off
        triProjected.p[0] = Vector_Div(triProjected.p[0], triProjected.p[0].w);
        triProjected.p[1] = Vector_Div(triProjected.p[1], triProjected.p[1].w);
        triProjected.p[2] = Vector_Div(triProjected.p[2], triProjected.p[2].w);

        // X/Y are inverted so put them back
        triProjected.p[0].x *= -1.0f;
        triProjected.p[1].x *= -1.0f;
        triProjected.p[2].x *= -1.0f;
        triProjected.p[0].y *= -1.0f;
        triProjected.p[1].y *= -1.0f;
        triProjected.p[2].y *= -1.0f;


        // Scale into view
        vec3d vOffsetView = {1, 1, 0};
        triProjected.p[0] = Vector_Add(triProjected.p[0], vOffsetView);
        triProjected.p[1] = Vector_Add(triProjected.p[1], vOffsetView);
        triProjected.p[2] = Vector_Add(triProjected.p[2], vOffsetView);
        triProjected.p[0].x *= 0.5f * (float)xres;
        triProjected.p[0].y *= 0.5f * (float)yres;
        triProjected.p[1].x *= 0.5f * (float)xres;
        triProjected.p[1].y *= 0.5f * (float)yres;
        triProjected.p[2].x *= 0.5f * (float)xres;
        triProjected.p[2].y *= 0.5f * (float)yres;

        //store the triangles for sorting
        vecTrianglesToRaster.push_back(triProjected);
      }
    }
  }

  // hacky way to render triangles in correct order
  std::sort(vecTrianglesToRaster.begin(), vecTrianglesToRaster.end(), [](triangle &t1, triangle &t2) {
      float z1 = (t1.p[0].z + t1.p[1].z + t1.p[2].z) / 3.0f;
      float z2 = (t2.p[0].z + t2.p[1].z + t2.p[2].z) / 3.0f;
      return z1 > z2;
      });

  // Loop through all transformed, viewed, projected, and sorted triangles
  for (auto &triToRaster : vecTrianglesToRaster) {
    // Clip triangles against all four screen edges, this could yield
    // a bunch of triangles, so create a queue that we traverse to 
    //  ensure we only test new triangles generated against planes
    triangle clipped[2];
    std::list<triangle> listTriangles;

    // Add initial triangle
    listTriangles.push_back(triToRaster);
    int nNewTriangles = 1;

    for (int p = 0; p < 4; p++)
    {
      int nTrisToAdd = 0;
      while (nNewTriangles > 0)
      {
        // Take triangle from front of queue
        triangle test = listTriangles.front();
        listTriangles.pop_front();
        nNewTriangles--;

        // Clip it against a plane. We only need to test each 
        // subsequent plane, against subsequent new triangles
        // as all triangles after a plane clip are guaranteed
        // to lie on the inside of the plane. I like how this
        // comment is almost completely and utterly justified
        switch (p)
        {
          case 0:	nTrisToAdd = Triangle_ClipAgainstPlane({ 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, test, clipped[0], clipped[1], debug); break;
          case 1:	nTrisToAdd = Triangle_ClipAgainstPlane({ 0.0f, (float)yres - 1, 0.0f }, { 0.0f, -1.0f, 0.0f }, test, clipped[0], clipped[1], debug); break;
          case 2:	nTrisToAdd = Triangle_ClipAgainstPlane({ 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, test, clipped[0], clipped[1], debug); break;
          case 3:	nTrisToAdd = Triangle_ClipAgainstPlane({ (float)xres - 1, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, test, clipped[0], clipped[1], debug); break;
        }

        // Clipping may yield a variable number of triangles, so
        // add these new ones to the back of the queue for subsequent
        // clipping against next planes
        for (int w = 0; w < nTrisToAdd; w++){
          listTriangles.push_back(clipped[w]);
        }
      }
      nNewTriangles = listTriangles.size();
    }  
    for (auto &t : listTriangles) {
      // Rasterize triangle
      FillTriangle(renderer, t, t.color);

      if (debug) {
        DrawTriangleWire(renderer, t, black);
      }
    }
  }    

  SDL_RenderPresent(renderer);
  return SDL_APP_CONTINUE;
}

////////////////////////////// quit app //////////////////////////////
void SDL_AppQuit(void *appstate, SDL_AppResult result) {}
