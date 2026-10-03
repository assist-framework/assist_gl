#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/menu/GLInteractionMenu.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_InternalDataContainer.h>

namespace assist::ast {

namespace AST_GLInteractionMenu {

void read_camera(gl::OpenGlViewer * viewer, AstElement * elmt) {
    auto e = elmt->as<AstInternalDataElement>();
    if (! e) return;

    auto local_camera = gl::CameraFactory::create(e->getClassName());
    if (local_camera) AstLoadFactory::invoke(local_camera,e);
    viewer->setDynamicCamera(local_camera);
}

void read_interaction(gl::OpenGlViewer * viewer, AstElement * elmt) {
    auto e = elmt->as<AstInternalDataElement>();
    if (! e) return;

    auto local_camera = gl::InteractionFactory::create(e->getClassName());
    if (local_camera) AstLoadFactory::invoke(local_camera,e);

    viewer->setDynamicInteraction(local_camera);
}

bool load(gl::GLInteractionMenu * menu, AstElement * elmt) {
    auto e = elmt->as<AstInternalDataElement>();
    if (! e) return false;

    AST_ParamsContainer::load(menu,e);

    for (auto child : e->getChilds()) {
        if (child->getClassName() == "Camera") {
            for (auto c : child->getChilds()) {
                read_camera(menu->getGLViewer(),c.get());
            }
        } else if (child->getClassName() == "Interaction") {
            for (auto c : child->getChilds()) {
                read_interaction(menu->getGLViewer(),c.get());
            }
        } else {
            std::cerr << "GLRenderingFrame cannot load " << child->getClassName() << std::endl;
        }
    }

    return true;
}

bool save(gl::GLInteractionMenu * menu,  AstElement * elmt) {
    auto e = elmt->as<AstInternalDataElement>();
    if (! e) return false;

    if (menu->getGLViewer()->getFrame()->getCamera()) {
        auto c = AstInternalDataElement::create("Camera");
        e->addChild(c);

        auto camera = menu->getGLViewer()->getFrame()->getCamera();

        auto c_child = AstInternalDataElement::create(core::helper::NameDecoder::decodeClassName(typeid(*camera)));

        if (AstSaveFactory::invoke(camera,c_child.get()))
            c->addChild(c_child);
    }

    if (menu->getGLViewer()->getFrame()->getInteraction()) {
        auto c = AstInternalDataElement::create("Interaction");
        e->addChild(c);

        auto interaction = menu->getGLViewer()->getFrame()->getInteraction();

        auto i_child = AstInternalDataElement::create(core::helper::NameDecoder::decodeClassName(typeid(*interaction)));

        if (AstSaveFactory::invoke(interaction,i_child.get()))
            c->addChild(i_child);
    }



    return true;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    AstSaveFactory::add<gl::GLInteractionMenu>(&save);
    AstLoadFactory::add<gl::GLInteractionMenu>(&load);
}

}

}
