#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

//namespace AST_VisualFlags {

//    bool save(gl::VisualFlags * frame, AstElement * e) {
//        for (auto it = frame->cbegin();it!=frame->cend();it++) {
//            auto c = e->createChild(it->second->getClassName());
//            AstSaveFactory::invoke(it->second.get(),c);
//        }

//        return true;
//    }


//    bool load(gl::VisualFlags * gl, AstElement * parent) {
//        for (auto it=parent->childs().cbegin();it!=parent->childs().cend();it++) {
//            for (auto it2=gl->getFlags().cbegin();it2!=gl->getFlags().cend();it2++) {
//                if (it2->second->getName() == (*it)->Value()) {
//                    AstLoadFactory::invoke(it2->second.get(),*it);
//                }
//            }
//        }

//        return true;
//    }

//    static void initPlugin(void) __attribute__((constructor));
//    static void initPlugin(void) {
//        AstSaveFactory::add<gl::VisualFlags>(&save);
//        AstLoadFactory::add<gl::VisualFlags>(&load);
//    }

//}



namespace AST_DisplayFlag {

    bool save(gl::DisplayFlag * c, AstElement * parent) {
        return AST_ParamsContainer::save(c,parent);
    }

    bool load(gl::DisplayFlag * c, AstElement * parent) {
        return AST_ParamsContainer::load(c,parent);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstSaveFactory::add<gl::DisplayFlag>(&save);
        AstLoadFactory::add<gl::DisplayFlag>(&load);
    }

}

}
