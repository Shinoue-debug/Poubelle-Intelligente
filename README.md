# Poubelle intelligente — aperçu d’interface

La page GitHub Pages est une démonstration interactive : un stickman est représenté à
5 cm du capteur; le bouton de détection anime le couvercle, joue un bip et ajoute des
événements fictifs. Elle ne pilote pas de capteur ni de servomoteur réel.

## Important sur le firmware présent

Le fichier `arduino_edutrack.ino` actuellement dans ce dépôt décrit EduTrack, un compteur
d’entrées et de sorties avec capteurs infrarouges et communication vers un serveur PHP.
Il ne contient pas le firmware d’une poubelle intelligente. L’interface de démonstration
est donc séparée de ce sketch et n’est pas connectée à du matériel.

Pour une intégration réelle, il faudra publier le sketch de la poubelle, préciser le
capteur et le mécanisme de couvercle utilisés, puis définir le protocole de communication
entre l’Arduino et l’interface.

## Aperçu

https://shinoue-debug.github.io/Poubelle-Intelligente/
