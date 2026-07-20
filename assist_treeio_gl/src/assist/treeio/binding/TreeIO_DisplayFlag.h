#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/gl/GLContext.h>

namespace assist::treeio {

// bool save(gl::GLRenderingFrame * frame, TreeElement::SPtr e) {
//     save((core::ParamsContainer*) frame,e);

//     // e->setAttribute("camera_id",frame->getCamera()->getCameraId());

//     if (frame->getCamera()) {
//         auto c = TreeElement::create(frame->getCamera()->getClassName());
//         TreeIOFactory::save(frame->getCamera(),c);
//         e->insertEndChild(c);
//     }
// }


// bool load(gl::GLRenderingFrame * gl, TreeElement::SPtr menu) {

//     return true;
// }

}

