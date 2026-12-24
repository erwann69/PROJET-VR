#include "Salle.h"

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;

namespace maternelle {

void Salle::DefinirDimensions(const DimensionsSalle &dims) {
    mDims = dims;
}

void Salle::DessinerBloc(NkRender3D *r3d,
                         NkMeshHandle cube,
                         const NkVec3f &centre,
                         const NkVec3f &taille,
                         const NkVec3f &teinte,
                         float32 rugosite) const {
    NkDrawCall3D dc;
    dc.mesh = cube;
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = {
        { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f },
        { centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f }
    };
    dc.tint = teinte;
    dc.metallic = 0.0f;
    dc.roughness = rugosite;
    r3d->Submit(dc);
}

void Salle::DessinerMetreVirtuel(NkRender3D *r3d, NkMeshHandle cube) const {
    const float32 debutX = -0.50f;
    const float32 posY = 0.01f;
    const float32 posZ = -1.20f;
    const float32 segmentL = 0.10f;

    for (int32 i = 0; i < 10; ++i) {
        const bool pair = (i % 2) == 0;
        const NkVec3f couleur = pair
            ? NkVec3f{ 0.95f, 0.80f, 0.10f }
            : NkVec3f{ 0.12f, 0.12f, 0.14f };
        const float32 cx = debutX + (static_cast<float32>(i) + 0.5f) * segmentL;
        DessinerBloc(r3d, cube, { cx, posY, posZ }, { segmentL, 0.02f, 0.08f }, couleur, 0.4f);
    }

    DessinerBloc(r3d, cube, { -0.53f, 0.50f, posZ }, { 0.02f, 1.00f, 0.02f },
                 { 0.90f, 0.25f, 0.20f }, 0.4f);
}

void Salle::Dessiner(NkRender3D *r3d, NkMeshSystem *meshes) const {
    const NkMeshHandle cube = meshes->GetCube();
    const float32 l = mDims.largeurX;
    const float32 p = mDims.longueurZ;
    const float32 h = mDims.hauteurY;
    const float32 ep = 0.12f;

    DessinerBloc(r3d, cube, { 0.0f, -0.05f, 0.0f }, { l, 0.10f, p },
                 { 0.76f, 0.62f, 0.45f }, 0.75f);
    DessinerBloc(r3d, cube, { 0.0f, h + 0.05f, 0.0f }, { l, 0.10f, p },
                 { 0.94f, 0.94f, 0.92f }, 0.90f);

    const NkVec3f teinteMur = { 0.92f, 0.90f, 0.84f };
    DessinerBloc(r3d, cube, { 0.0f, h * 0.5f, -p * 0.5f - ep * 0.5f }, { l, h, ep }, teinteMur, 0.85f);
    DessinerBloc(r3d, cube, { 0.0f, h * 0.5f,  p * 0.5f + ep * 0.5f }, { l, h, ep }, teinteMur, 0.85f);
    DessinerBloc(r3d, cube, { -l * 0.5f - ep * 0.5f, h * 0.5f, 0.0f }, { ep, h, p }, teinteMur, 0.85f);
    DessinerBloc(r3d, cube, {  l * 0.5f + ep * 0.5f, h * 0.5f, 0.0f }, { ep, h, p }, teinteMur, 0.85f);

    const float32 porteLarg = 0.57f;
    const float32 porteHaut = 1.96f;
    const float32 zPorte = p * 0.5f - 2.33f - porteLarg * 0.5f;
    DessinerBloc(r3d, cube, { l * 0.5f - 0.02f, porteHaut * 0.5f, zPorte },
                 { 0.05f, porteHaut, porteLarg }, { 0.52f, 0.33f, 0.18f }, 0.60f);

    const float32 fenLarg = 0.91f;
    const float32 fenHaut = 1.19f;
    const float32 zFen = -p * 0.5f + 0.49f + fenLarg * 0.5f;
    const float32 yFen = 0.90f + fenHaut * 0.5f;
    DessinerBloc(r3d, cube, { -l * 0.5f + 0.02f, yFen, zFen },
                 { 0.05f, fenHaut, fenLarg }, { 0.55f, 0.78f, 0.92f }, 0.25f);

    DessinerMetreVirtuel(r3d, cube);
}

} // namespace maternelle
