#ifndef MAIN_MATRIX_FRAME_MATH_H
#define MAIN_MATRIX_FRAME_MATH_H

#include "common_types.h"
#include "main/192E0.h"

void buildMat34FromFrame(Mat4x3, Mat4x3, f32);
void buildMat34FromFrameScaled3(Mat4x3, Mat4x3, Vec3f);
// The type of the second argument might be wrong, can't say for certain at the moment...
void extractFrameFromMat34(Mat4x3, Mat4x3);
void setFrameFromEulerAngles(Mat4x3, f32, f32, f32);
void computeFrameEulerAngles(Mat4x3, Vec3f);
void orthonormalizeFrame(Mat4x3);
void orthonormalizeFrameAndSnapToZero(Mat4x3);

#endif
