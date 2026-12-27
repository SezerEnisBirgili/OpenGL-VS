#include <glad/glad.h>
#include "renderState.h"

void RenderState::setDefaultState() const
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    glDisable(GL_BLEND);

    glFrontFace(GL_CCW);
    glEnable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glDisable(GL_CLIP_DISTANCE0);
    glDisable(GL_SCISSOR_TEST);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilMask(0xFF);

    setMirrorState(false);
    setDebugState(false, false);
}

void RenderState::setMirrorState(const bool enabled) const
{
    glFrontFace(enabled ? GL_CW : GL_CCW);

    if (enabled) glEnable(GL_CLIP_DISTANCE0);
    else         glDisable(GL_CLIP_DISTANCE0);
}

void RenderState::setDebugState(const bool cullFace, const bool wireframe) const
{
    cullFace ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
}

void RenderState::beginOutlineMask() const
{
    glDepthFunc(GL_LEQUAL);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(0xFF);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
}

void RenderState::beginOutlineDraw() const
{
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glStencilMask(0x00);
    glDepthMask(GL_FALSE);
}

void RenderState::setMSAA(const bool enabled) const 
{
    if (enabled) glEnable(GL_MULTISAMPLE);
    else         glDisable(GL_MULTISAMPLE);
}