#pragma once

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <system_error>

namespace maternelle {

struct EtatAgencement {
    int version = 1;
    bool modeEnfant = false;
    int objetActif = 0;
    float decalageIpd = 0.0f;
};

class PersistanceScene {
public:
    static constexpr const char *kDossierConfig = "config";
    static constexpr const char *kFichierAgencement = "config/agencement.txt";

    static bool Sauvegarder(const EtatAgencement &etat, char *messageErr, std::size_t tailleErr) {
        std::error_code ec;
        std::filesystem::create_directories(kDossierConfig, ec);
        if (ec) {
            std::snprintf(messageErr, tailleErr, "creation dossier %s impossible (%s)",
                          kDossierConfig, ec.message().c_str());
            return false;
        }

        std::FILE *f = std::fopen(kFichierAgencement, "w");
        if (!f) {
            std::snprintf(messageErr, tailleErr, "ouverture ecriture impossible sur %s",
                          kFichierAgencement);
            return false;
        }

        const int objetBorne = std::clamp(etat.objetActif, 0, 5);
        const float ipdBorne = std::clamp(etat.decalageIpd, -0.02f, 0.02f);

        const int ecrit = std::fprintf(
            f,
            "format_version=%d\nmode_enfant=%d\nobjet_actif=%d\ndecalage_ipd=%.4f\n",
            etat.version,
            etat.modeEnfant ? 1 : 0,
            objetBorne,
            ipdBorne);
        std::fclose(f);

        if (ecrit <= 0) {
            std::snprintf(messageErr, tailleErr, "ecriture incomplete dans %s", kFichierAgencement);
            return false;
        }
        return true;
    }

    static bool Charger(EtatAgencement &etat, char *messageErr, std::size_t tailleErr) {
        std::FILE *f = std::fopen(kFichierAgencement, "r");
        if (!f) {
            std::snprintf(messageErr, tailleErr, "fichier absent (%s)", kFichierAgencement);
            return false;
        }

        int version = 0;
        int modeEnfant = 0;
        int objetActif = 0;
        float decalageIpd = 0.0f;

        const int lus = std::fscanf(
            f,
            "format_version=%d mode_enfant=%d objet_actif=%d decalage_ipd=%f",
            &version,
            &modeEnfant,
            &objetActif,
            &decalageIpd);
        std::fclose(f);

        if (lus < 3 || version != 1) {
            std::snprintf(messageErr, tailleErr, "format invalide ou corrompu (lus=%d, v=%d)",
                          lus, version);
            return false;
        }

        etat.version = version;
        etat.modeEnfant = (modeEnfant != 0);
        etat.objetActif = std::clamp(objetActif, 0, 5);
        etat.decalageIpd = (lus == 4) ? std::clamp(decalageIpd, -0.02f, 0.02f) : 0.0f;
        return true;
    }

    static void Reinitialiser(EtatAgencement &etat) {
        etat.version = 1;
        etat.modeEnfant = false;
        etat.objetActif = 0;
        etat.decalageIpd = 0.0f;
    }
};

} // namespace maternelle