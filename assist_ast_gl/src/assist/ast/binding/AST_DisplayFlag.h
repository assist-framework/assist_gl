#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>

namespace assist::ast {

// bool save(gl::GLRenderingFrame * frame, AstElement::SPtr e) {
//     save((core::ParamsContainer*) frame,e);

//     // e->setAttribute("camera_id",frame->getCamera()->getCameraId());

//     if (frame->getCamera()) {
//         auto c = AstElement::create(frame->getCamera()->getClassName());
//         AstFactory::save(frame->getCamera(),c);
//         e->insertEndChild(c);
//     }
// }


// bool load(gl::GLRenderingFrame * gl, AstElement::SPtr menu) {

//     return true;
// }

}

