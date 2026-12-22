#pragma once

#include "ecs/components.h"
#include "gameplay/player.h"
#include "renderer/frame/RenderData.h"
#include "renderer/frame/materialBinder.h"
#include "renderer/frame/meshDrawer.h"

class SkyBox {
public:
    SkyBox(Registry& reg, MeshDrawer& drawer, MaterialBinder& binder);

    void applySkyBox(const ViewParams& params) const;

private:
    Registry& registry;
    const MeshDrawer& drawer;
    const MaterialBinder& binder;

    int skyBoxTextureId;
    int skyBoxMeshId;
    int skyBoxShaderId;
};