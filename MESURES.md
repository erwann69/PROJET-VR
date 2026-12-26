# Mesures S4 — VR-04 (Classe de maternelle)

- **Date :** 26/12/2026
- **Machine :** NVIDIA GeForce GTX 1070 (Windows 10/11, `llvm-mingw` / `libc++`, build `Debug`)
- **Backend :** DirectX 11 (`NK_GFX_BACKEND=dx11`, VSync actif à 60 Hz)
- **Incident Vulkan :** `VK_ERROR_DEVICE_LOST` en `EndOneShot` (contourné par DX11 pour les mesures)
- **Résolution fenêtre :** 1280×640 (`640×640` par œil par défaut)

| Scénario | Résolution œil | ms/img | FPS | Notes |
| :--- | :---: | :---: | :---: | :--- |
| Stéréo 2 yeux (avant opti) | 640×640 | 16,66–16,67 | 60,0 | Verrouillé VSync, `Visibles J/L/R: 0/1/1` |
| Mono 1 œil (coût stéréo) | 640×640 | 16,67 (pic 17,23) | 60,0 (min 58,0) | Verrouillé VSync, boucle limitée à 1 œil |
| Stéréo 2 yeux (après opti) | 320×320 | 16,66–16,67 | 60,0 | Verrouillé VSync, `largeurOeil = width/4`, `hauteurOeil = height/2` |

## Analyse
- Avec la **VSync active à 60 Hz**, la GTX 1070 tient facilement le budget de **16,67 ms/img** sur cette scène simple en stéréo comme en mono.
- Le passage à **320×320 par œil** (division par 4 du nombre de pixels rendus par rapport à 640×640) maintient une stabilité parfaite à 60,0 FPS sans pic au-dessus de 16,67 ms/img.
- Le contournement **DirectX 11** (`NK_GFX_BACKEND=dx11`) a permis d'éliminer le crash `VK_ERROR_DEVICE_LOST` rencontré sous Vulkan en mode `Debug`.
