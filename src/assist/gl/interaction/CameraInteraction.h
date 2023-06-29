#pragma once

#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

class CameraInteraction : public BaseInteraction {
public:

    CameraInteraction() {}

    virtual ~CameraInteraction()
    {}

    void mouseLeftPressed() {
        if (getContext()->getCamera())
            getContext()->getCamera()->mouseLeftPressed();
    }

    void mouseRightPressed() {
        if (getContext()->getCamera())
            getContext()->getCamera()->mouseRightPressed();
    }

    void mouseLeftReleased() {
        if (getContext()->getCamera())
            getContext()->getCamera()->mouseLeftReleased();
    }

    void mouseRightReleased() {
        if (getContext()->getCamera())
            getContext()->getCamera()->mouseRightReleased();
    }

    void mouseMoveEvent(int x, int y) {
        if (getContext()->getCamera())
            getContext()->getCamera()->mouseMoveEvent(x,y);
    }

    void wheelEvent(double delta,bool ctrlPressed) {
        if (getContext()->getCamera())
            getContext()->getCamera()->wheelEvent(delta,ctrlPressed);
    }

};


}
