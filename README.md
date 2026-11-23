# Gomoku

Gomoku (variante Ninuki-renju : captures de paires) en C++17 avec une interface SFML, une IA Min-Max
et des aides visuelles pour vérifier chaque règle pendant l'évaluation.

---

## Démarrage rapide

```bash
brew install sfml            # obligatoire
brew install googletest      # uniquement pour make test
make                         # construit ./Gomoku
./Gomoku
```

Prérequis : SFML 3 et un compilateur C++17 (`g++` / clang). Le Makefile trouve SFML et Google Test avec
`pkg-config` (Linux), sinon dans leur dossier [Homebrew](https://brew.sh) (macOS).

## Commandes

| Commande | Effet |
|----------|-------|
| `make` / `make all` / `make Gomoku` | Compile l'exécutable `./Gomoku` (sans relink : un second `make` ne fait rien) |
| `make run` | Compile puis lance le jeu |
| `make test` | Compile et lance les tests Google Test (`bin/GomokuTests`) |
| `make arena` | Compile `bin/arena`, qui fait s'affronter deux réglages de l'IA pour mesurer sa force : `./bin/arena 10 4 10` joue profondeur 10 contre profondeur 4 sur 10 ouvertures, couleurs échangées |
| `make clean` | Supprime les objets (`obj/`) |
| `make fclean` | Supprime les objets, les tests et `./Gomoku` |
| `make re` | `fclean` puis `all` |

Lancer une partie des tests : `./bin/GomokuTests --gtest_filter=GameEndgameTest.*`

---

## Évaluation

### Partie obligatoire

| Exigence du sujet | Statut | Comment le vérifier |
|-------------------|:------:|---------------------|
| Exécutable `Gomoku`, Makefile avec `$(NAME)`, `all`, `clean`, `fclean`, `re`, sans relink | ✅ | `make` deux fois : la seconde fois, rien n'est recompilé |
| Plateau 19×19 et interface graphique jouable | ✅ | Écran de démarrage, puis clic sur une intersection |
| Partie contre l'IA | ✅ | Écran de démarrage : « Humain contre IA », choix de qui commence ; le panneau indique qui joue Noir et Blanc |
| IA Min-Max, profondeur ≥ 10 | ✅ | Negamax avec élagage alpha-bêta, approfondi coup par coup jusqu'à 10 (voir « Comment l'IA réfléchit »). La profondeur atteinte s'affiche dans le panneau à chaque coup ; elle est plus faible quand le coup est forcé ou la partie déjà décidée |
| Temps moyen de l'IA < 500 ms, timer affiché | ✅ | Panneau « Réflexion de l'IA » : dernier coup, min, max et moyenne, qui passe en rouge au-delà de 500 ms ; le temps de chaque coup est dans l'historique (`H`) |
| Hotseat (2 humains) avec suggestion de coups | ✅ | « Humain contre humain » : le coach est actif d'office, pastilles vertes numérotées = coups suggérés (ceux à 10 % ou moins du meilleur score, 5 au plus), listés dans le panneau avec ce que vaut chacun, temps de calcul affiché |
| Victoire par alignement de 5 pierres ou plus | ✅ | En fin de partie, un trait traverse l'alignement gagnant |
| Captures de paires (et seulement de paires) | ✅ | Une croix rouge marque les pierres capturées ; l'historique (`H`) liste les cases prises |
| Victoire à 10 pierres capturées | ✅ | Panneau « Captures » : `n / 10` pour chaque joueur |
| Capture de fin de partie (casser un alignement, ou gagner si 4 paires déjà perdues) | ✅ | Un trait violet traverse l'alignement menacé et un encadré dit qui a un tour pour le casser ; avec le coach, les captures qui le cassent sont marquées |
| Double-trois interdit (sauf s'il capture) | ✅ | Coup refusé avec la popup « Double-trois interdit » ; avec le coach, ces cases portent un sens interdit |
| Le programme ne plante pas | ✅ | 164 tests unitaires (`make test`) sur les règles, l'IA et le déroulé de partie |
| Processus de debug du raisonnement de l'IA pendant qu'elle réfléchit (recommandé) | ✅ | Touche `D` : pendant la recherche, profondeur, positions évaluées et meilleur coup provisoire en direct ; ensuite les coups étudiés avec leur rang et ce que vaut chacun (« gagne en 3 coups », « retard de 56 »), et la ligne de jeu prévue (pierres numérotées). Le temps, la profondeur et le nombre de positions de chaque coup sont dans l'historique (`H`) |

### Bonus

Le sujet compte au plus 5 bonus.

| Bonus | Ce qu'il apporte | Comment le voir |
|-------|------------------|-----------------|
| Coach contre l'IA | Suggestions, menaces, cases interdites, numéros de coups, légalité de la case survolée | Touche `C` |
| Annuler / rétablir | Retour exact à n'importe quel coup ; contre l'IA, revient directement au tour de l'humain | Flèches gauche / droite |
| Historique des coups | Heure, joueur, couleur, case, temps de recherche, profondeur, positions évaluées et captures de chaque coup, défilable | Touche `H` |
| Aides visuelles aux règles | Alignement gagnant, pierres capturées, capture de fin de partie, compteur de tours, légende complète | Toujours visibles |
| IA non bloquante | La recherche tourne en arrière-plan : la fenêtre reste fluide pendant que l'IA réfléchit | Pendant le tour de l'IA |
| Règles d'ouverture Pro, Swap, Swap2 | **Pro** : la première pierre noire au centre, la deuxième à 3 cases ou plus du centre. **Swap** : le premier joueur pose 3 pierres (noire, blanche, noire), l'autre choisit sa couleur. **Swap2** : l'autre peut aussi poser 2 pierres de plus (blanche, noire) et laisser le premier choisir. L'IA sait poser l'ouverture et choisir sa couleur | Écran de démarrage : « Règle d'ouverture » ; un encadré du panneau dit qui doit faire quoi, un carré rouge guide la règle Pro, le choix de couleur se fait par boutons en bas du plateau. Annuler revient d'abord sur le choix de couleur |
| IA contre IA | Deux IA s'affrontent, un coup toutes les 0,4 s au plus vite ; `Espace` met en pause, gauche / droite avancent coup par coup. Pratique pour mesurer le temps moyen sur une partie entière | Écran de démarrage : « IA contre IA » |

Autres extras : popup des règles (`I`), thème clair / sombre (`P`), choix de qui commence contre l'IA,
thèmes cachés pendant la partie : `Entrée` arc-en-ciel animé, `K` chats, `G` chiens (pierres remplacées par des
animaux qui flottent aussi sur la fenêtre ; la même touche revient au thème normal).

---

## Raccourcis clavier

| Touche | Action |
|--------|--------|
| Clic gauche | Poser une pierre |
| `R` | Recommencer (retour à l'écran de démarrage) |
| `Échap` | Quitter |
| Flèche gauche | Annuler le dernier coup (contre l'IA : jusqu'au tour de l'humain) |
| Flèche droite | Rétablir |
| `C` | Coach : suggestions, menaces, cases interdites, numéros de coups |
| `D` | Debug : raisonnement de l'IA (recherche en direct, coups étudiés, ligne de jeu prévue) |
| `I` | Règles de la partie |
| `H` | Historique des coups (flèches haut / bas ou molette pour défiler) |
| `P` | Thème clair / sombre |
| `Espace` | Pause / reprise (IA contre IA) |

Quand une popup est ouverte, n'importe quelle touche ou un clic la ferme (sauf haut / bas, qui font défiler l'historique).

## Légende du plateau

Chaque forme a un sens : un trait pour un alignement, une croix pour une capture, une pastille pour un coup à
jouer, un cercle pour une menace. La légende est rappelée en bas de la fenêtre.

| Marque | Signification | Visible |
|--------|---------------|---------|
| Point sur une pierre (ou son numéro en couleur) | Dernier coup joué | Toujours |
| Trait vert | Alignement gagnant | Fin de partie |
| Trait violet | Alignement de 5 qui peut encore être cassé par une capture | Capture de fin de partie |
| Croix rouge | Pierre capturée au dernier coup | Après une capture |
| Carré rouge | Zone où la deuxième pierre noire est interdite | Ouverture Pro, 3e coup |
| Pastille verte numérotée | Coup suggéré (1 = le meilleur) : à 10 % ou moins du meilleur score de l'IA, 5 au plus | Coach |
| Cercle orange | Pierres adverses qui menacent (trois ou quatre ouverts) | Coach |
| Croix orange | Case où l'adversaire capturerait une de vos paires | Coach |
| Sens interdit rouge | Double-trois interdit pour le joueur courant | Coach |
| Pastille violette | Capture qui casse l'alignement adverse | Coach, capture de fin de partie |
| Pastille grise numérotée | Coup étudié par l'IA, par rang | Debug |
| Pierres translucides numérotées | Ligne de jeu prévue par l'IA : son coup, la réponse attendue, etc. | Debug |

---

## Comment l'IA réfléchit

Le code est dans `src/ai/`, une brique par fichier.

| Brique | Fichier | Idée |
|--------|---------|------|
| Plateau de recherche | `search_board` | Un plateau fait pour poser et reprendre une pierre des centaines de milliers de fois par seconde : bordure de « murs » autour de la grille, captures incluses, retour arrière exact |
| Heuristique | `search_board` | Un alignement de 5 tient dans une fenêtre de 5 cases. Chaque fenêtre qui ne contient qu'une couleur est un 5 encore possible, et vaut 1, 6, 40 ou 250 points selon qu'elle contient 1, 2, 3 ou 4 pierres. Un trois ouvert tient dans plus de fenêtres qu'un trois bloqué : l'ouverture compte sans cas particulier. S'y ajoutent les paires capturées. Le total est tenu à jour à chaque pierre : seules les 4 lignes qui passent par la case sont recalculées |
| Min-Max | `search` | Negamax : une position vaut, pour le joueur au trait, le meilleur de « moins la valeur après chacun de ses coups ». L'élagage alpha-bêta abandonne un coup dès qu'il est prouvé moins bon qu'un autre déjà trouvé. Les fins de partie sont celles du sujet : 5 alignés, 10 pierres capturées, capture de fin |
| Choix des coups | `move_generator` | Chaque coup candidat est noté (ce qu'il construit, ce qu'il bloque, ce qu'il capture) et les meilleurs sont essayés d'abord. Face à une menace, seules les réponses qui ne perdent pas sur-le-champ sont gardées : gagner tout de suite, bloquer un quatre, répondre à un trois ouvert |
| Approfondissement | `search` | La recherche regarde 1 coup devant, puis 2, puis 3… jusqu'à 10, chaque passe donnant à la suivante le meilleur coup à essayer en premier. Elle s'arrête si le budget de 400 ms ne suffit pas pour la passe suivante : il reste toujours une réponse complète |
| Mémoire | `transposition_table` | Une même position revient par plusieurs ordres de coups. Son résultat est rangé sous un hash Zobrist (un XOR par pierre posée) et réutilisé |

Mesure sur 4 parties IA contre IA (144 coups) : 69 ms par coup en moyenne, 400 ms au pire, profondeur 10
atteinte sauf sur 4 coups de début de partie.

## Architecture

```
include/ et src/
├── core/        Règles, sans SFML : Board (grille + captures), Rules (fonctions pures), Game (tour, statut, undo/redo)
├── ai/          IA Min-Max : SearchBoard, generateMoves(), Search, TranspositionTable ; AiEngine::search() → coups notés + ligne prévue
├── app/         Session (déroulé de partie, recherche IA en arrière-plan), GomokuApp (fenêtre, boucle, entrées)
├── ui/          UIState (instantané d'une frame), libellés, palette
└── rendering/   Rendu SFML : plateau, panneau, barre du bas, popups, écran de démarrage
tests/           Tests Google Test
```
