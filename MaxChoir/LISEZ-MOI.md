# Max Choir — guide

Ce dossier contient le code source. Il faut le compiler une fois pour obtenir le plugin.
La méthode ci-dessous le fait gratuitement en ligne, pour Windows et Mac.

## 1. Compiler avec GitHub
1. Créez un compte sur https://github.com
2. Bouton **New repository**, nom `MaxChoir`, puis **Create repository**.
3. Sur votre ordinateur, décompressez le zip.
4. Sur la page du dépôt : **uploading an existing file**, puis glissez TOUT le contenu
   du dossier `MaxChoir` (y compris le dossier `.github`). Cliquez **Commit changes**.
5. Vérifiez que `.github/workflows/build.yml` apparaît. Sinon : **Add file > Create new file**,
   tapez ce chemin comme nom et collez-y le contenu du fichier.
6. Onglet **Actions** : attendez la coche verte (souvent 10 à 20 minutes).
   Croix rouge : ouvrez l'étape en erreur, copiez le message et envoyez-le à Claude.
7. Ouvrez l'exécution terminée. En bas, **Artifacts** : téléchargez Windows et/ou Mac.

## 2. Installer
**Windows** : décompressez, puis copiez le dossier `Max Choir.vst3` dans
`C:\Program Files\Common Files\VST3\`

**Mac** : décompressez (deux fois), copiez `Max Choir.vst3` dans
`/Library/Audio/Plug-Ins/VST3/`. Si le Mac le bloque, ouvrez Terminal et tapez :
`sudo xattr -cr "/Library/Audio/Plug-Ins/VST3/Max Choir.vst3"`

## 3. Dans Cubase
Redémarrez Cubase. Sur la piste voix, ajoutez un Insert : **Max Choir** (catégorie Modulation).
Sur une piste mono, Cubase peut garder le résultat en mono : pour la largeur stéréo,
placez le plugin sur une piste stéréo ou sur une piste FX stéréo (envoi, avec Mélange à 100 %).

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
