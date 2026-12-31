# Max Choir — guide

Ce dossier contient le code source. Il faut le compiler une fois pour obtenir le plugin.
La méthode ci-dessous le fait gratuitement en ligne, pour Windows et Mac.

## Les deux versions
- **Max Choir Mono** : entrée et sortie mono.
- **Max Choir Stereo** : entrée mono ou stéréo, sortie stéréo.

Formats : VST3 (Windows et Mac), AU (Mac). Pro Tools (AAX) n'est pas pris en charge.

## Installation
Fermez votre logiciel et supprimez l'ancien `Max Choir.vst3`.

- Windows : les dossiers `.vst3` vont dans `C:\Program Files\Common Files\VST3\`
- Mac : `.vst3` dans `/Library/Audio/Plug-Ins/VST3/`,
  `.component` dans `/Library/Audio/Plug-Ins/Components/`
- Si le Mac bloque un plugin : `sudo xattr -cr "chemin du plugin"`

## Réglages
| Réglage | Rôle |
|---|---|
| Voix | nombre de chanteurs (2 à 32) |
| Désaccord | variation de justesse entre les voix |
| Décalage | écart d'attaque entre les voix |
| Largeur | étalement stéréo |
| Octave grave / aiguë | voix ajoutées une octave plus bas / haut |
| Espace | réverbération |
| Mélange | voix d'origine (0 %) vers chœur seul (100 %) |
| Sortie | volume final |

Double-clic sur un bouton : valeur par défaut. 5 préréglages dans le menu en haut à droite.
Meilleur résultat : une voix seule, propre, sans réverbération.

## Avant de vendre le plugin
Il utilise JUCE (licence AGPLv3 ou commerciale) : lisez les conditions sur https://juce.com
Une distribution à des clients Mac demande aussi une signature Apple payante.
