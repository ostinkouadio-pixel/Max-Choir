# OST.mix Batterie Pro (version 1.0, a tester)

Plugin d'effet pour le bus batterie : coupe-bas, gate, EQ 3 bandes, transitoires,
compression parallele, saturation, largeur stereo, 18 presets et reglage auto du niveau.

Formats : VST3 (FL Studio, Cubase, Ableton, Reaper, Studio One), AU (Logic, GarageBand).
Pas d'AAX (Pro Tools) : il faut un compte developpeur Avid et une signature PACE.

## Compiler sans installer d'outils (GitHub)
1. Creez un depot GitHub (prive) et envoyez-y TOUT le contenu de ce dossier,
   y compris le dossier cache `.github` (plus facile depuis un ordinateur).
2. Onglet "Actions" > "Compiler Batterie Pro" > "Run workflow".
3. Telechargez les fichiers BatteriePro-Windows et BatteriePro-macOS.
   Un depot prive a un quota de minutes gratuites limite (macOS en consomme plus).

## Installer
- Windows : copier `Batterie Pro.vst3` dans `C:\Program Files\Common Files\VST3`
- Mac : VST3 dans `/Library/Audio/Plug-Ins/VST3`, AU dans `/Library/Audio/Plug-Ins/Components`

## Utiliser
Choisir un preset, cliquer "Reglage auto", jouer le passage le plus fort, recliquer.
Le reglage auto ajuste seulement le niveau d'entree (crete a -12 dBFS).

## Avant de vendre
- Marque : OST.mix (code Ostm). Ne plus changer les codes apres la premiere vente.
- Tester dans chaque logiciel, et passer l'outil gratuit `pluginval`.
- Licence JUCE : verifier sur juce.com que votre chiffre d'affaires reste dans le palier
  gratuit, sinon prendre la licence payante.
- Mac : sans certificat Apple (programme developpeur payant) et notarisation,
  macOS bloquera le plugin chez vos clients. Windows : signature conseillee.
- Les presets sont des points de depart : les affiner a l'oreille sur de vraies batteries.
