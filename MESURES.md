# Mesures S4 / S5 — VR-04 (Classe de maternelle)

- **Date :** 31/12/2026
- **Machine :** NVIDIA GeForce GTX 1070 (Windows 10/11, `llvm-mingw`, build `Debug`)
- **Backend :** DirectX 11 (`NK_GFX_BACKEND=dx11`, `NK_VSYNC=0` demandé)
- **Options dans `src/main.cpp` :** `NK_VSYNC`, `NK_XR_EYES`, `NK_EYE_DIV_W`, `NK_EYE_DIV_H`

| Scénario | Résolution œil | ms/img (global) | rendu (ms) | FPS | Notes |
| :--- | :---: | :---: | :---: | :---: | :--- |
| Stéréo 2 yeux (`NK_XR_EYES=2`) | 639×632 | 16,66–16,67 | 15,73–16,19 | 60,0 | `NK_EYE_DIV_W=2 NK_EYE_DIV_H=1` |
| Mono 1 œil (`NK_XR_EYES=1`) | 639×632 | 16,47–16,67 | 15,72–16,09 | 60,0–60,7 | `NK_EYE_DIV_W=2 NK_EYE_DIV_H=1` |
| Stéréo 2 yeux opti (`NK_XR_EYES=2`) | 319×316 | 16,62–16,66 | 15,82–16,32 | 60,0–60,2 | `NK_EYE_DIV_W=4 NK_EYE_DIV_H=2` |

## Reproductibilité
- **2 yeux pleine rés. :** `set NK_GFX_BACKEND=dx11 && set NK_VSYNC=0 && set NK_XR_EYES=2 && set NK_EYE_DIV_W=2 && set NK_EYE_DIV_H=1`
- **1 œil pleine rés. :** `set NK_GFX_BACKEND=dx11 && set NK_VSYNC=0 && set NK_XR_EYES=1 && set NK_EYE_DIV_W=2 && set NK_EYE_DIV_H=1`
- **2 yeux réduit :** `set NK_GFX_BACKEND=dx11 && set NK_VSYNC=0 && set NK_XR_EYES=2 && set NK_EYE_DIV_W=4 && set NK_EYE_DIV_H=2`

## Analyse & limite observée
- Malgré `NK_VSYNC=0` demandé sur la fenêtre, le bloc `rEcran->Present()` reste plafonné autour de ~16 ms (60 Hz) sur ce backend DX11 / simulateur XR ; la mesure `rendu=` englobe donc encore la présentation.
- Les 3 configurations restent dans le budget de **16,67 ms/img (60 FPS)** sur la GTX 1070, et tous les paramètres de test sont désormais pilotables par variables d'environnement directement dans `src/main.cpp`.

