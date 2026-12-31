# VR-19 : la salle polyvalente et la mise en place d'un spectacle

But : reconstruire la salle 001 du bloc pédagogique 2 en réalité virtuelle, pour qu'une troupe de danse prépare les marques au sol scène par scène.

## Comment construire

Le projet utilise Jenga 2.12.1 avec le kit R3D 1.1.0, compilé avec Clang 18 et libc++.

Dans un terminal PowerShell :

```powershell
cd D:\Users\steve\vr19-salle-polyvalent\VR19
$env:Path = "D:\Users\steve\AppData\Local\Programs\NKCode\tools\compilers\llvm-mingw\bin;" + $env:Path
$env:JENGA_KITS = "D:\Users\steve\vr19-salle-polyvalent\Kits"
jenga.exe build --config Debug --platform Windows --target VR19App --no-daemon --toolchain clang-mingw --jenga-file "D:\Users\steve\vr19-salle-polyvalent\VR19\VR19.jenga"
```

## Comment lancer

```powershell
cd D:\Users\steve\vr19-salle-polyvalent\VR19
$env:Path = "D:\Users\steve\AppData\Local\Programs\NKCode\tools\compilers\llvm-mingw\bin;" + $env:Path
$env:JENGA_KITS = "D:\Users\steve\vr19-salle-polyvalent\Kits"
jenga.exe run VR19App --config Debug --platform Windows --no-daemon --toolchain clang-mingw --jenga-file "D:\Users\steve\vr19-salle-polyvalent\VR19\VR19.jenga" --no-console
```

Le simulateur NKXR démarre sans casque. La fenêtre montre les deux yeux.

## Version du kit

- R3D 1.1.0
- Jenga 2.12.1
- Clang 18.1.8
- NKCode 1.8.2

## Etat actuel

- salle 001 aux dimensions 877 cm × 701 cm × 350 cm ;
- deux yeux dans le simulateur ;
- temps d'image mesuré sur la machine de Steve ;
- cinq objets lus depuis `assets/scenes/scene_01.txt` ;
- sélection, saisie et déplacement clavier ;
- téléportation directe avec trois positions ;
- panneau, son, sauvegarde, essai personne servie et paquet final à faire.
