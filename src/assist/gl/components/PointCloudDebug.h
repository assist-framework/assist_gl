#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualParams.h>

namespace assist::gl {
///TODO: Make it a task and not mandatory
class PointCloudDebug : public assist::gl::VisualModel<std::vector<Vector3>>{
public:

    core::Params<double> d_scale;
    core::Params<Vec4f> d_color;

    PointCloudDebug(core::BaseDataContainer * point_cloud)
    : assist::gl::VisualModel<std::vector<Vector3>>(point_cloud)
    , d_scale(initParams(&d_scale , 0.005, "scale",  "Visual Params"))
    , d_color(initParams(&d_color , Vec4f(1,0,0,1), "color",  "Visual Params"))
    {}

    virtual void computeBBox(assist::gl::BoundingBox * bbox) override {
        std::vector<Vector3> * point_cloud = getThis();

        if(point_cloud->empty()) return;
        Vector3 min = point_cloud->operator[](0);
        Vector3 max = min;
        for (unsigned i = 0; i < point_cloud->size(); i++){
            if (point_cloud->at(i).x() < min.x()) min[0] = point_cloud->at(i).x();
            if (point_cloud->at(i).y() < min.y()) min[1] = point_cloud->at(i).y();
            if (point_cloud->at(i).z() < min.z()) min[2] = point_cloud->at(i).z();
            if (point_cloud->at(i).x() > max.x()) max[0] = point_cloud->at(i).x();
            if (point_cloud->at(i).y() > max.y()) max[1] = point_cloud->at(i).y();
            if (point_cloud->at(i).z() > max.z()) max[2] = point_cloud->at(i).z();
        }
        bbox->include(min);
        bbox->include(max);
    }

    virtual void draw() override {
        std::vector<Vector3> * point_cloud = getThis();
        DrawTool draw_tool;
        const double radius = d_scale.getValue();
        for(unsigned i = 0; i < point_cloud->size(); i++)
            draw_tool.drawSphere((*point_cloud)[i],radius,d_color.getValue());
    }
};
}
