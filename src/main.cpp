#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKLogger/NkLog.h"
#include "NKTime/NkChrono.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKXR/NKXR.h"

#include "piece/Salle.h"
#include "interaction/CatalogueObjets.h"
#include "interaction/PersistanceScene.h"

#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "PROJET-VR (Classe Maternelle VR-04)";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

int LireEnvInt(const char *nom, int defaut) {
    const char *val = std::getenv(nom);
    if (!val || *val == '\0') {
        return defaut;
    }
    return std::atoi(val);
}

void SauvegarderEtat(const maternelle::GestionnaireVR04 &vr04, int objetActif, float32 decalageIpd) {
    maternelle::EtatAgencement etat{ 1, vr04.EstModeEnfant(), objetActif, decalageIpd };
    char err[128] = { 0 };
    if (!maternelle::PersistanceScene::Sauvegarder(etat, err, sizeof(err))) {
        logger.Errorf("[Agencement] %s\n", err);
        return;
    }
    logger.Infof("[Agencement] Sauvegarde ok -> %s (ipd=%+.1f mm)\n",
                 maternelle::PersistanceScene::kFichierAgencement, decalageIpd * 1000.0f);
}

void ChargerEtat(maternelle::GestionnaireVR04 &vr04, int &objetActif, float32 &decalageIpd) {
    maternelle::EtatAgencement etat;
    char err[128] = { 0 };
    if (!maternelle::PersistanceScene::Charger(etat, err, sizeof(err))) {
        logger.Infof("[Agencement] %s\n", err);
        return;
    }
    if (etat.modeEnfant != vr04.EstModeEnfant()) {
        vr04.BasculerHauteur();
    }
    objetActif = etat.objetActif;
    decalageIpd = etat.decalageIpd;
    logger.Infof("[Agencement] Recharge ok (enfant=%d, objet=%d, ipd=%+.1f mm)\n",
                 etat.modeEnfant ? 1 : 0, objetActif, decalageIpd * 1000.0f);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const int vsyncEnv = LireEnvInt("NK_VSYNC", 1);
    const int yeuxEnv = LireEnvInt("NK_XR_EYES", static_cast<int>(nkxr::NK_XR_EYE_COUNT));
    const uint32 nombreYeux = (yeuxEnv == 1) ? 1u : static_cast<uint32>(nkxr::NK_XR_EYE_COUNT);
    const int divW = LireEnvInt("NK_EYE_DIV_W", 2);
    const int divH = LireEnvInt("NK_EYE_DIV_H", 1);

    NkWindowConfig cfg;
    cfg.title = "PROJET-VR - Classe de maternelle (VR-04)";
    cfg.width = 1280;
    cfg.height = 640;
    cfg.centered = true;
    cfg.vsync = (vsyncEnv != 0);

    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        logger.Errorf("[PROJET-VR] Impossible d'ouvrir la fenetre\n");
        return 1;
    }

    nkxr::NkXrSessionDesc xd;
    xd.window = &fenetre;
    nkxr::NkXrApplyEnvOverrides(xd);
    nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
    if (session == nullptr) {
        logger.Errorf("[PROJET-VR] Session XR refusee\n");
        return 2;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        logger.Errorf("[PROJET-VR] Aucun backend graphique disponible\n");
        nkxr::NkXrSession::Destroy(session);
        return 3;
    }

    NkRenderer *rEcran = NkRenderer::Create(
        device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        logger.Errorf("[PROJET-VR] Echec init rEcran\n");
        nkxr::NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 4;
    }

    const uint32 largeurOeil = devInit.width / static_cast<uint32>(divW > 0 ? divW : 2);
    const uint32 hauteurOeil = devInit.height / static_cast<uint32>(divH > 0 ? divH : 1);

    NkRendererConfig cfgScene = NkRendererConfig::ForGame(devInit.api, largeurOeil, hauteurOeil);
    cfgScene.Disable(NK_SS_RENDER2D);
    cfgScene.Disable(NK_SS_TEXT);
    cfgScene.Disable(NK_SS_OVERLAY);
    cfgScene.Enable(NK_SS_OFFSCREEN);

    NkRenderer *rScene = NkRenderer::Create(device, cfgScene);
    if (rScene == nullptr || !rScene->Initialize()) {
        logger.Errorf("[PROJET-VR] Echec init rScene\n");
        NkRenderer::Destroy(rEcran);
        nkxr::NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 5;
    }

    NkOffscreenTarget *ciblesYeux[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };
    for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
        NkOffscreenDesc od;
        od.width = largeurOeil;
        od.height = hauteurOeil;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = false;
        od.name = (oeil == 0) ? "OeilGauche" : "OeilDroit";
        ciblesYeux[oeil] = rEcran->CreateOffscreen(od);
        if (ciblesYeux[oeil] == nullptr) {
            logger.Errorf("[PROJET-VR] Cible hors ecran refusee pour oeil %u\n", oeil);
            NkRenderer::Destroy(rScene);
            NkRenderer::Destroy(rEcran);
            nkxr::NkXrSession::Destroy(session);
            NkDeviceFactory::Destroy(device);
            return 6;
        }
    }

    logger.Infof("[PROJET-VR] Backend : %s | XR : %s | vsync=%d eyes=%u res=%ux%u\n",
                 NkGraphicsApiName(devInit.api), session->GetSystemInfo().systemName,
                 cfg.vsync ? 1 : 0, nombreYeux, largeurOeil, hauteurOeil);

    maternelle::Salle salle;
    salle.DefinirDimensions({ 2.64f, 5.88f, 3.00f });

    maternelle::GestionnaireVR04 vr04;
    int objetActif = 0;
    float32 decalageIpd = 0.0f;
    nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
    ChargerEtat(vr04, objetActif, decalageIpd);

    int64 debutMesureNs = NkChrono::Now().nanoseconds;
    uint64 compteurImages = 0;
    uint64 totalImages = 0;
    float64 cumulRenduMs = 0.0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            } else if (const auto *key = ev->As<NkKeyPressEvent>()) {
                const NkKey k = key->GetKey();
                if (k == NkKey::NK_ESCAPE) {
                    tourne = false;
                } else if (k == NkKey::NK_UP) {
                    decalageIpd += 0.002f;
                } else if (k == NkKey::NK_DOWN) {
                    decalageIpd -= 0.002f;
                } else if (k == NkKey::NK_H) {
                    vr04.BasculerHauteur();
                    logger.Infof("[VR-04] Mode %s (yeux %.2f m, portee %.2f m)\n",
                                 vr04.EstModeEnfant() ? "ENFANT" : "ADULTE",
                                 vr04.HauteurYeux(), vr04.PorteeMain());
                } else if (k == NkKey::NK_TAB) {
                    objetActif = (objetActif + 1) % 6;
                    logger.Infof("[VR-04] Objet selectionne : #%d\n", objetActif);
                } else if (k == NkKey::NK_J) {
                    vr04.DeplacerObjet(objetActif, { -0.10f, 0.0f, 0.0f });
                } else if (k == NkKey::NK_L) {
                    vr04.DeplacerObjet(objetActif, {  0.10f, 0.0f, 0.0f });
                } else if (k == NkKey::NK_I) {
                    vr04.DeplacerObjet(objetActif, {  0.0f, 0.0f, -0.10f });
                } else if (k == NkKey::NK_K) {
                    vr04.DeplacerObjet(objetActif, {  0.0f, 0.0f,  0.10f });
                } else if (k == NkKey::NK_F5) {
                    SauvegarderEtat(vr04, objetActif, decalageIpd);
                } else if (k == NkKey::NK_F9) {
                    ChargerEtat(vr04, objetActif, decalageIpd);
                } else if (k == NkKey::NK_R) {
                    maternelle::EtatAgencement defaut;
                    maternelle::PersistanceScene::Reinitialiser(defaut);
                    if (vr04.EstModeEnfant()) {
                        vr04.BasculerHauteur();
                    }
                    objetActif = defaut.objetActif;
                    decalageIpd = defaut.decalageIpd;
                    SauvegarderEtat(vr04, objetActif, decalageIpd);
                }
            }
        }

        nkxr::NkXrEvent xe;
        while (session->PollEvent(xe)) {
            if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY) {
                session->Begin();
            }
        }
        if (!tourne) {
            break;
        }

        bool vuesOk = false;
        nkxr::NkXrFrameState fs;
        const bool xrImage = session->WaitFrame(fs);
        if (xrImage) {
            session->BeginFrame();
            const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
            vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
        }

        const int64 debutRenduNs = NkChrono::Now().nanoseconds;
        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = rScene->GetRender3D();
            NkMeshSystem *meshes = rScene->GetMeshSystem();

            for (uint32 oeil = 0; oeil < nombreYeux; ++oeil) {
                rScene->SetFinalColorTarget(
                    rEcran->GetTextures()->GetRHIHandle(ciblesYeux[oeil]->GetColorResult()));
                rScene->FlushGraphRebuilds();
                r3d->ResetFrame();
                if (auto *mc = rScene->GetMaterialCollection()) {
                    mc->Upload();
                }

                NkCamera3DData cd;
                cd.nearPlane = 0.05f;
                cd.farPlane = 50.0f;

                if (vuesOk) {
                    const float32 signeOeil = (oeil == 0) ? -0.5f : 0.5f;
                    const NkVec3f droite = vues[oeil].orientation * NkVec3f{ 1.0f, 0.0f, 0.0f };
                    cd.position = vues[oeil].position + droite * (signeOeil * decalageIpd);
                    cd.position.y = vr04.HauteurYeux();
                    cd.target = cd.position + (vues[oeil].orientation * NkVec3f{ 0.0f, 0.0f, -1.0f });
                    cd.up = vues[oeil].orientation * NkVec3f{ 0.0f, 1.0f, 0.0f };
                } else {
                    const float32 xOeil = (oeil == 0) ? -0.032f : 0.032f;
                    const float32 yYeux = vr04.HauteurYeux();
                    cd.position = { xOeil, yYeux, 2.20f };
                    cd.target = { xOeil, yYeux - 0.35f, -0.80f };
                    cd.up = { 0.0f, 1.0f, 0.0f };
                }

                NkCamera3D cam(cd);
                if (vuesOk) {
                    cam.SetFovAsym(vues[oeil].fov.angleLeft,
                                   vues[oeil].fov.angleRight,
                                   vues[oeil].fov.angleUp,
                                   vues[oeil].fov.angleDown);
                } else {
                    cam.SetFOV(75.0f);
                    cam.SetAspect(largeurOeil, hauteurOeil);
                }

                NkSceneContext sctx;
                sctx.camera = cam;
                sctx.time = static_cast<float32>(totalImages) / 60.0f;
                r3d->SetIBLStrength(0.45f);

                NkLightDesc lumiere;
                lumiere.type = NkLightType::NK_DIRECTIONAL;
                lumiere.direction = { -0.4f, -1.0f, -0.3f };
                lumiere.color = { 1.0f, 0.97f, 0.90f };
                lumiere.intensity = 2.8f;
                lumiere.castShadow = false;
                sctx.lights.PushBack(lumiere);

                r3d->BeginScene(sctx);
                salle.Dessiner(r3d, meshes);
                vr04.Dessiner(r3d, meshes);

                if (auto *graph = rScene->GetRenderGraph()) {
                    graph->Execute(cmd);
                }

                if (auto *r2d = rEcran->GetRender2D()) {
                    const float32 xPanneau = static_cast<float32>(oeil * largeurOeil);
                    r2d->DrawImage(ciblesYeux[oeil]->GetColorResult(),
                                   { xPanneau, 0.0f, static_cast<float32>(largeurOeil), static_cast<float32>(hauteurOeil) });
                }
            }

            rEcran->Present();
            rEcran->EndFrame();
        }
        cumulRenduMs += static_cast<float64>(NkChrono::Now().nanoseconds - debutRenduNs) * 1e-6;

        if (xrImage) {
            nkxr::NkXrFrameEndInfo fe;
            fe.displayTime = fs.predictedDisplayTime;
            session->EndFrame(fe);
        }

        ++compteurImages;
        ++totalImages;

        const int64 maintenantNs = NkChrono::Now().nanoseconds;
        const float64 ecouleSec = static_cast<float64>(maintenantNs - debutMesureNs) * 1e-9;
        if (ecouleSec >= 2.0) {
            const float64 msParImage = (ecouleSec * 1000.0) / static_cast<float64>(compteurImages);
            const float64 fps = static_cast<float64>(compteurImages) / ecouleSec;
            const float64 renduParImageMs = cumulRenduMs / static_cast<float64>(compteurImages);
            const NkVec3f posAdulte{ 0.0f, 1.65f, 2.30f };
            logger.Infof("[Cadence] %.2f ms/img (%.1f FPS) | rendu=%.2f ms | vsync=%d eyes=%u res=%ux%u | IPD %+.1f mm | %s | Visibles J/L/R: %d/%d/%d\n",
                         msParImage, fps, renduParImageMs, cfg.vsync ? 1 : 0, nombreYeux, largeurOeil, hauteurOeil,
                         decalageIpd * 1000.0f,
                         vr04.EstModeEnfant() ? "ENFANT" : "ADULTE",
                         vr04.CoinVisibleDepuisAdulte(0, posAdulte) ? 1 : 0,
                         vr04.CoinVisibleDepuisAdulte(1, posAdulte) ? 1 : 0,
                         vr04.CoinVisibleDepuisAdulte(2, posAdulte) ? 1 : 0);
            debutMesureNs = maintenantNs;
            compteurImages = 0;
            cumulRenduMs = 0.0;
        }
    }

    NkRenderer::Destroy(rScene);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    nkxr::NkXrSession::Destroy(session);
    return 0;
}