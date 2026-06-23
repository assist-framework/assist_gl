#pragma once

#include <assist/core/type/Vec.h>
#include <string>
#include <iostream>
#include <vector>

namespace assist::gl {

class DrawTool {
public :

    static void setMaterial(const Vec4f &colour);

	static void setMaterial(const Vec4f &colour,const Vec4f &_emissive,const Vec4f &_specular, const float shininess);

    static void resetMaterial(const Vec4f &colour);

    static void resetMaterial();

    static void drawTriangleFan(const std::vector<Vec3d> &points, const std::vector<Vec3d>  &normal, const Vec4f & colour);

    static void drawTriangleStrip(const std::vector<Vec3d> &points, const std::vector<Vec3d>  &normal, const Vec4f & colour);

    static void drawCone(const Vec3d& p1, const Vec3d &p2, double radius1, double radius2, const Vec4f& colour, int subd=16);

    static void drawCylinder(const Vec3d& p1, const Vec3d &p2, double radius, const Vec4f & colour,  int subd=16);

    static void drawArrow(const Vec3d & P, const Vec3d & N, double radius, const Vec4f &colour, int subd=16);

    static void drawLine(const Vec3d &p1, const Vec3d &p2, const Vec4f& colour);

    static void drawSphere( const Vec3d &p, float radius, const Vec4f& colour);

    static void draw3DText(const Vec3d &p, float scale, const Vec4f &color, const char* text);

};

}
