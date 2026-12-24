#include "CatalogueObjets.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace maternelle {

namespace {
bool SegmentCoupeAABB(const NkVec3f &a, const NkVec3f &b, const NkVec3f &minB, const NkVec3f &maxB) {
    float32 tmin = 0.0f;
    float32 tmax = 1.0f;
    const float32 orig[3] = { a.x, a.y, a.z };
    const float32 dir[3]  = { b.x - a.x, b.y - a.y, b.z - a.z };
    const float32 bmin[3] = { minB.x, minB.y, minB.z };
    const float32 bmax[3] = { maxB.x, maxB.y, maxB.z };

    for (int i = 0; i < 3; ++i) {
        if (dir[i] == 0.0f) {
            if (orig[i] < bmin[i] || orig[i] > bmax[i]) return false;
        } else {
            const float32 invD = 1.0f / dir[i];
            float32 t1 = (bmin[i] - orig[i]) * invD;
            float32 t2 = (bmax[i] - orig[i]) * invD;
            if (t1 > t2) { const float32 tmp = t1; t1 = t2; t2 = tmp; }
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) return false;
        }
    }
    return true;
}
} // namespace

GestionnaireVR04::GestionnaireVR04() {
    mObjets[0] = { "Meuble principal", { -0.35f, 0.825f, -1.80f }, { 1.65f, 1.65f, 1.00f }, { 0.65f, 0.48f, 0.32f }, false, true };
    mObjets[1] = { "Pouf",             {  0.70f, 0.130f, -0.50f }, { 0.25f, 0.26f, 0.25f }, { 0.12f, 0.45f, 0.55f }, false, true };
    mObjets[2] = { "Binatone",         { -0.95f, 0.300f,  0.60f }, { 0.31f, 0.60f, 0.31f }, { 0.88f, 0.90f, 0.92f }, true,  true };
   mObjets[3] = { "Tabouret bois", {  0.65f, 0.310f,  1.10f }, { 0.24f, 0.62f, 0.24f }, { 0.58f, 0.39f, 0.22f }, false, true };

    mObjets[4] = { "Bouilloire",       {  0.20f, 0.100f,  0.20f }, { 0.13f, 0.20f, 0.13f }, { 0.25f, 0.72f, 0.76f }, true,  true };
    mObjets[5] = { "Armoire grise",    { -0.85f, 0.600f, -0.40f }, { 0.60f, 1.20f, 0.45f }, { 0.35f, 0.38f, 0.42f }, true,  false };

    mCoins[0] = { "Jeu",     {  0.45f, -1.60f }, { 1.20f, 1.40f }, 4 };
    mCoins[1] = { "Lecture", {  0.45f,  0.40f }, { 1.10f, 1.30f }, 3 };
    mCoins[2] = { "Repos",   {  0.00f,  2.10f }, { 1.50f, 1.10f }, 4 };
}

void GestionnaireVR04::BasculerHauteur() {
    mModeEnfant = !mModeEnfant;
}

void GestionnaireVR04::DeplacerObjet(int index, const NkVec3f &delta) {
    if (index < 0 || index >= 6) return;
    mObjets[index].position.x += delta.x;
    mObjets[index].position.z += delta.z;
}

bool GestionnaireVR04::CoinTropPetit(int index) const {
    if (index < 0 || index >= 3) return false;
    const float32 surface = mCoins[index].tailleXZ.x * mCoins[index].tailleXZ.y;
    const float32 minRequise = static_cast<float32>(mCoins[index].placesDemandees) * 0.65f;
    return surface < minRequise;
}

bool GestionnaireVR04::CoinVisibleDepuisAdulte(int index, const NkVec3f &posAdulte) const {
    if (index < 0 || index >= 3) return false;
    const NkVec3f cible{ mCoins[index].centreXZ.x, 0.30f, mCoins[index].centreXZ.y };
    for (int i = 0; i < 6; ++i) {
        const NkVec3f half = mObjets[i].taille * 0.5f;
        const NkVec3f minB = mObjets[i].position - half;
        const NkVec3f maxB = mObjets[i].position + half;
        if (SegmentCoupeAABB(posAdulte, cible, minB, maxB)) {
            return false;
        }
    }
    return true;
}

void GestionnaireVR04::Dessiner(NkRender3D *r3d, NkMeshSystem *meshes) const {
    const NkMeshHandle cube = meshes->GetCube();

    for (int i = 0; i < 6; ++i) {
        const ObjetClasse &o = mObjets[i];
        const bool alerteDanger = o.fragileOuDanger && (o.position.y - o.taille.y * 0.5f < 1.0f);
        NkDrawCall3D dc;
        dc.mesh = cube;
        dc.transform = NkMat4f::Translate(o.position) * NkMat4f::Scale(o.taille);
        dc.aabb = { o.position - o.taille * 0.5f, o.position + o.taille * 0.5f };
        dc.tint = alerteDanger ? NkVec3f{ 0.95f, 0.22f, 0.18f } : o.couleur;
        dc.metallic = 0.0f;
        dc.roughness = 0.6f;
        r3d->Submit(dc);
    }

    const NkVec3f posAdulte{ 0.0f, 1.65f, 2.30f };
    for (int c = 0; c < 3; ++c) {
        const CoinSol &coin = mCoins[c];
        const bool petit = CoinTropPetit(c);
        const bool visible = CoinVisibleDepuisAdulte(c, posAdulte);
        NkDrawCall3D dc;
        dc.mesh = cube;
        dc.transform = NkMat4f::Translate({ coin.centreXZ.x, 0.015f, coin.centreXZ.y }) *
                       NkMat4f::Scale({ coin.tailleXZ.x, 0.03f, coin.tailleXZ.y });
        dc.aabb = { { coin.centreXZ.x - coin.tailleXZ.x * 0.5f, 0.0f, coin.centreXZ.y - coin.tailleXZ.y * 0.5f },
                    { coin.centreXZ.x + coin.tailleXZ.x * 0.5f, 0.03f, coin.centreXZ.y + coin.tailleXZ.y * 0.5f } };
        dc.tint = petit ? NkVec3f{ 0.90f, 0.55f, 0.10f } : (visible ? NkVec3f{ 0.20f, 0.78f, 0.45f } : NkVec3f{ 0.65f, 0.20f, 0.75f });
        dc.metallic = 0.0f;
        dc.roughness = 0.85f;
        r3d->Submit(dc);
    }
}

} // namespace maternelle
