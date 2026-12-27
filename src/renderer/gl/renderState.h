#pragma once

class RenderState 
{
public:
    void setDefaultState() const;
    void setMirrorState(const bool enabled) const;
    void setDebugState(const bool cullFace, const bool wireframe) const;
    void beginOutlineMask() const;
    void beginOutlineDraw() const;
    void setMSAA(const bool enabled) const;
};

inline RenderState renderState;