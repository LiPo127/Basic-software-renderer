#pragma once

//std lib
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>

struct vec3d {
  float x = 0;
  float y = 0;
  float z = 0;
  float w = 1;
};

struct triangle {
	vec3d p[3];
	vec3d color {1, 1, 1, 1};
};

struct mesh
{
	std::vector<triangle> tris;
	void LoadFromObjectFile(std::string sFilename);
};

struct mat4x4 {
	float m[4][4] = { 0 };
};
