#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/menu/GLRenderingMenu.h>

namespace assist::ast {
 
// namespace AST_BaseMenuGL {

//     bool load(gl::BaseMenuGL * , AstElement * ) {
//     //    rendering_menu->getAttribute("GL_CULL_FACE",m_GL_CULL_FACE);
//     //    rendering_menu->getAttribute("GL_NORMALIZE",m_GL_NORMALIZE);
//     //    rendering_menu->getAttribute("GL_BLEND",m_GL_BLEND);
//     //    rendering_menu->getAttribute("GL_DEPTH_TEST",m_GL_DEPTH_TEST);
//     //    rendering_menu->getAttribute("GL_COLOR_MATERIAL",m_GL_COLOR_MATERIAL);
//     //    rendering_menu->getAttribute("GL_LINE_SMOOTH",m_GL_LINE_SMOOTH);
//     //    rendering_menu->getAttribute("GL_MULTISAMPLE",m_GL_MULTISAMPLE);
//     //    rendering_menu->getAttribute("GL_LIGHT_MODEL_LOCAL_VIEWER",m_GL_LIGHT_MODEL_LOCAL_VIEWER);
//     //    rendering_menu->getAttribute("GL_LIGHT_MODEL_TWO_SIDE",m_GL_LIGHT_MODEL_TWO_SIDE);
//     //    rendering_menu->getAttribute("GL_LIGHT_MODEL_AMBIENT",m_GL_LIGHT_MODEL_AMBIENT);
//     //    rendering_menu->getAttribute("lmodel_ambient",m_lmodel_ambient);
//     //    rendering_menu->getAttribute("lmodel_twoside",m_lmodel_twoside);
//     //    rendering_menu->getAttribute("lmodel_local",m_lmodel_local);
//     //    rendering_menu->getAttribute("lmodel_specref",m_lmodel_specref);

//     //    rendering_menu->getAttribute("backgroundColor",m_backgroundColor);
//     //    rendering_menu->getAttribute("resolution",m_resolution);

//     //    rendering_menu->getAttribute("show_axis",m_show_axis);
//     //    rendering_menu->getAttribute("show_bbox",m_show_bbox);

//     //    for (unsigned i=0;i<rendering_menu->childs().size();i++) {
//     //        if (rendering_menu->childs()[i]->Value() == "Light") {
//     //            int num = -1;
//     //            rendering_menu->childs()[i]->getAttribute("num",num);

//     //            if (num <0 || num>=8) continue;

//     //            auto & light = m_scene_lights.getLights(num);

//     //            light.use = true;
//     //            rendering_menu->childs()[i]->getAttribute("ambient",light.ambientLight);
//     //            rendering_menu->childs()[i]->getAttribute("diffuseLight",light.diffuseLight);
//     //            rendering_menu->childs()[i]->getAttribute("specular",light.specular);
//     //            rendering_menu->childs()[i]->getAttribute("lightPosition",light.lightPosition);
//     //            rendering_menu->childs()[i]->getAttribute("draw",light.draw);
//     //        }
//     //    }

//         return true;
//     }

//     bool save(gl::BaseMenuGL * ,  AstElement * ) {
//     //    auto rendering_menu = AstElement::create(className());

//     //    rendering_menu->setAttribute("GL_CULL_FACE",m_GL_CULL_FACE);
//     //    rendering_menu->setAttribute("GL_NORMALIZE",m_GL_NORMALIZE);
//     //    rendering_menu->setAttribute("GL_BLEND",m_GL_BLEND);
//     //    rendering_menu->setAttribute("GL_DEPTH_TEST",m_GL_DEPTH_TEST);
//     //    rendering_menu->setAttribute("GL_COLOR_MATERIAL",m_GL_COLOR_MATERIAL);
//     //    rendering_menu->setAttribute("GL_LINE_SMOOTH",m_GL_LINE_SMOOTH);
//     //    rendering_menu->setAttribute("GL_MULTISAMPLE",m_GL_MULTISAMPLE);
//     //    rendering_menu->setAttribute("GL_LIGHT_MODEL_LOCAL_VIEWER",m_GL_LIGHT_MODEL_LOCAL_VIEWER);
//     //    rendering_menu->setAttribute("GL_LIGHT_MODEL_TWO_SIDE",m_GL_LIGHT_MODEL_TWO_SIDE);
//     //    rendering_menu->setAttribute("GL_LIGHT_MODEL_AMBIENT",m_GL_LIGHT_MODEL_AMBIENT);
//     //    rendering_menu->setAttribute("lmodel_ambient",m_lmodel_ambient);
//     //    rendering_menu->setAttribute("lmodel_twoside",m_lmodel_twoside);
//     //    rendering_menu->setAttribute("lmodel_local",m_lmodel_local);
//     //    rendering_menu->setAttribute("lmodel_specref",m_lmodel_specref);

//     //    rendering_menu->setAttribute("backgroundColor",m_backgroundColor);
//     //    rendering_menu->setAttribute("resolution",m_resolution);

//     //    rendering_menu->setAttribute("show_axis",m_show_axis);
//     //    rendering_menu->setAttribute("show_bbox",m_show_bbox);

//     //    for (unsigned i=0;i<8;i++) {
//     //        if (! m_scene_lights.getLights(i).use) continue;

//     //        auto & light = m_scene_lights.getLights(i);

//     //        auto light_elm = core::helper::AstElement::create("Light");

//     //        light_elm->setAttribute("num",i);
//     //        light_elm->setAttribute("ambient",light.ambientLight);
//     //        light_elm->setAttribute("diffuseLight",light.diffuseLight);
//     //        light_elm->setAttribute("specular",light.specular);
//     //        light_elm->setAttribute("lightPosition",light.lightPosition);
//     //        light_elm->setAttribute("draw",light.draw);

//     //        rendering_menu->insertEndChild(light_elm);
//     //    }

//     //    menu->insertEndChild(rendering_menu);.

//         return true;
//     }

//     static void initPlugin(void) __attribute__((constructor));
//     static void initPlugin(void) {
//         AstSaveFactory::add<gl::BaseMenuGL>(&save);
//         AstLoadFactory::add<gl::BaseMenuGL>(&load);
//     }

// }
    
}
