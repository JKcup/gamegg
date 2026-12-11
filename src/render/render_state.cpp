
#include "render/render_state.h"

#include <glad/gl.h>

void RenderState::Initialize() {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glEnable(GL_BLEND);
    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );
}

void RenderState::EnableDepthTest() {
    glEnable(GL_DEPTH_TEST);
}

void RenderState::DisableDepthTest() {
    glDisable(GL_DEPTH_TEST);
}

void RenderState::EnableBlending() {
    glEnable(GL_BLEND);
}

void RenderState::DisableBlending() {
    glDisable(GL_BLEND);
}

void RenderState::SetDepthWrite(bool enabled) {
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}
