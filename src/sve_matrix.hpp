#pragma once

//std lib

//sve lib
#include "sve_types.hpp"
#include "sve_vector.hpp"

vec3d Matrix_MultiplyVector(mat4x4 &m, vec3d &i);
mat4x4 Matrix_MakeIdentity();
mat4x4 Matrix_MakeRotationX(float fAngleRad);
mat4x4 Matrix_MakeRotationY(float fAngleRad);
mat4x4 Matrix_MakeRotationZ(float fAngleRad);
mat4x4 Matrix_MakeTranslation(float x, float y, float z);
mat4x4 Matrix_MakeProjection(float fFovDegrees, float fAspectRatio, float fNear, float fFar);
mat4x4 Matrix_MultiplyMatrix(mat4x4 &m1, mat4x4 &m2);
mat4x4 Matrix_QuickInverse(mat4x4 &m);
mat4x4 Matrix_PointAt(vec3d &pos, vec3d &target, vec3d &up);