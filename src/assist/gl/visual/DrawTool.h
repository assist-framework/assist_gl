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

    static void drawTriangleFan(const std::vector<Vector3> &points, const std::vector<Vector3>  &normal, const Vec4f & colour);

    static void drawTriangleStrip(const std::vector<Vector3> &points, const std::vector<Vector3>  &normal, const Vec4f & colour);

    static void drawCone(const Vector3& p1, const Vector3 &p2, double radius1, double radius2, const Vec4f& colour, int subd=16);

    static void drawCylinder(const Vector3& p1, const Vector3 &p2, double radius, const Vec4f & colour,  int subd=16);

    static void drawArrow(const Vector3 & P, const Vector3 & N, double radius, const Vec4f &colour, int subd=16);

    static void drawLine(const Vector3 &p1, const Vector3 &p2, const Vec4f& colour);

    static void drawSphere( const Vector3 &p, float radius, const Vec4f& colour);

    static void draw3DText(const Vector3 &p, float scale, const Vec4f &color, const char* text);

};

}
