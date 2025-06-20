#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/gl/GLContext.h>

namespace assist::xml {

// bool save(gl::GLRenderingFrame * frame, TreeElement::SPtr e) {
//     save((core::ParamsContainer*) frame,e);

//     // e->setAttribute("camera_id",frame->getCamera()->getCameraId());

//     if (frame->getCamera()) {
//         auto c = TreeElement::create(frame->getCamera()->getClassName());
//         xml::XMLFactory::save(frame->getCamera(),c);
//         e->insertEndChild(c);
//     }
// }


// bool load(gl::GLRenderingFrame * gl, TreeElement::SPtr menu) {

//     return true;
// }

}

