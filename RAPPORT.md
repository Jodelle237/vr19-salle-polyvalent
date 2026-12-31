# Rapport VR-19

## But

VR-19 doit reconstruire la salle 001 du bloc pédagogique 2 en réalité virtuelle, à l'échelle 1, pour une troupe de danse qui prépare les marques au sol scène par scène.

## Ce qui marche

- workspace Jenga créé ;
- R3D 1.1.0 chargé ;
- compilation Debug réussie ;
- simulateur NKXR actif ;
- deux yeux visibles ;
- salle 877 cm × 701 cm × 350 cm ;
- mètre virtuel visible ;
- temps d'image mesuré sur la machine de Steve ;
- cinq objets lus depuis `scene_01.txt` ;
- sélection, saisie et déplacement clavier ;
- téléportation directe vers trois positions.

## Ce qui ne marche pas encore

- les OBJ simples ne sont pas les vrais objets de la salle ;
- la saisie réelle VR n'est pas faite ;
- la téléportation par arc n'est pas faite ;
- le panneau lisible dans l'espace n'est pas fait ;
- le son placé n'est pas fait ;
- la sauvegarde/rechargement n'est pas fait ;
- les trois vues du public ne sont pas faites ;
- l'essai de la personne servie n'est pas fait ;
- le paquet final n'est pas fait ;
- la vidéo et la release v1.0 ne sont pas faites.

## Mesures

Le temps d'image de Steve est 16,917 ms pour 300 images, sur ASUSTeK GL702VT, Intel i7-6700HQ, NVIDIA GTX 970M, Vulkan, simulateur NKXR, fenêtre 960 × 480.

La mesure de Jodelle reste à faire.

## Part de chaque membre

- Steve : installation des outils, workspace Jenga, R3D, simulateur, mesure du temps d'image, objets scène, déplacement et téléportation de test.
- Jodelle : mesures, photos, documentation de la pièce et journal.

La répartition finale doit être vérifiée avec les commits poussés.
