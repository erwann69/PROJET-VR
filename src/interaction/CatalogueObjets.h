#pragma once

#include "NKMath/NKMath.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

namespace maternelle {

struct ObjetClasse {
    const char *nom;
    nkentseu::math::NkVec3f position;
    nkentseu::math::NkVec3f taille;
    nkentseu::math::NkVec3f couleur;
    bool fragileOuDanger;
    bool coteFiable;
};

struct CoinSol {
    const char *nom;
    nkentseu::math::NkVec2f centreXZ;
    nkentseu::math::NkVec2f tailleXZ;
    int placesDemandees;
};

class GestionnaireVR04 {
public:
    GestionnaireVR04();

    void BasculerHauteur();
    bool EstModeEnfant() const { return mModeEnfant; }
    nkentseu::float32 HauteurYeux() const { return mModeEnfant ? 1.00f : 1.65f; }
    nkentseu::float32 PorteeMain() const { return mModeEnfant ? 0.55f : 0.85f; }

    void DeplacerObjet(int index, const nkentseu::math::NkVec3f &delta);
    void Dessiner(nkentseu::renderer::NkRender3D *r3d,
                  nkentseu::renderer::NkMeshSystem *meshes) const;

    bool CoinTropPetit(int index) const;
    bool CoinVisibleDepuisAdulte(int index, const nkentseu::math::NkVec3f &posAdulte) const;

private:
    bool mModeEnfant = false;
    ObjetClasse mObjets[6]{};
    CoinSol mCoins[3]{};
};

} // namespace maternelle
