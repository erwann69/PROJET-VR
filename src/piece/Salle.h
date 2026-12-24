#pragma once

#include "NKMath/NKMath.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

namespace maternelle {

struct DimensionsSalle {
    nkentseu::float32 largeurX = 2.64f;
    nkentseu::float32 longueurZ = 5.88f;
    nkentseu::float32 hauteurY = 3.00f;
};

class Salle {
public:
    Salle() = default;

    void DefinirDimensions(const DimensionsSalle &dims);
    const DimensionsSalle &GetDimensions() const { return mDims; }

    void Dessiner(nkentseu::renderer::NkRender3D *r3d,
                  nkentseu::renderer::NkMeshSystem *meshes) const;

private:
    void DessinerBloc(nkentseu::renderer::NkRender3D *r3d,
                      nkentseu::renderer::NkMeshHandle cube,
                      const nkentseu::math::NkVec3f &centre,
                      const nkentseu::math::NkVec3f &taille,
                      const nkentseu::math::NkVec3f &teinte,
                      nkentseu::float32 rugosite) const;

    void DessinerMetreVirtuel(nkentseu::renderer::NkRender3D *r3d,
                              nkentseu::renderer::NkMeshHandle cube) const;

    DimensionsSalle mDims{};
};

} // namespace maternelle
