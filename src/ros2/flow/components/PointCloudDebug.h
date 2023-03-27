#pragma once

#include <ros2/flow/gl/VisualModel.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/gl/VisualParams.h>

namespace ros2::flow::gl {

class PointCloudDebug : public flow::gl::VisualModel<std::vector<Vector3>>{
public:

     flow::Params<double> d_scale;
     flow::Params<Vec4f> d_color;

     PointCloudDebug(ros2::flow::BaseDataContainer * point_cloud)
     : flow::gl::VisualModel<std::vector<Vector3>>(point_cloud)
     , d_scale(initParams(&d_scale , 0.005, "scale",  "Visual Params"))
     , d_color(initParams(&d_color , Vec4f(1,0,0,1), "color",  "Visual Params"))
     {


     }

     virtual void computeBBox(std::vector<Vector3> * point_cloud, flow::gl::BoundingBox * bbox) override
     {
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

     virtual void draw(std::vector<Vector3> * point_cloud) override {
        static DrawTool draw_tool;
        const double radius = d_scale.getValue();
        for(unsigned i = 0; i < point_cloud->size(); i++)
            draw_tool.drawSphere((*point_cloud)[i],radius,d_color.getValue());
     }
};
}
