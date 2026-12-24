# Deezer Status

Application Windows x64 en C++20 qui partage dans Discord la musique en cours sur Deezer Desktop.

## Fonctions

- Présence Discord de type « Écoute » avec artiste, titre et album.
- Position et durée du morceau envoyées à Discord.
- Bouton « Écouter sur Deezer » dans le statut.
- Interface Dear ImGui avec Win32 et DirectX 11.
- Pochette Windows dans l’interface et pochette Deezer dans le statut quand une correspondance est trouvée.

Discord n’affiche pas toujours une barre de progression pour une présence personnalisée. La position et la durée sont envoyées via les horodatages du statut.

## Compiler

Installe Visual Studio avec la charge de travail **Développement Desktop en C++** et le SDK Windows 10 ou 11. Double-clique sur `build.bat`. L’exécutable `DeezerStatus.exe` sera créé dans ce dossier.

Le projet inclut Dear ImGui 1.91.9b et sa licence dans `imgui`. Aucune bibliothèque ImGui séparée n’est à télécharger.

## Utiliser

Lance Deezer Desktop et Discord Desktop, puis ouvre `DeezerStatus.exe`. Active l’affichage de l’activité dans les paramètres de confidentialité Discord. La croix réduit l’application dans la zone de notification.

Le client ID Discord est configuré dans `main.cpp`.

## Aperçu

![Aperçu de Deezer Status](images/apercu.png)
