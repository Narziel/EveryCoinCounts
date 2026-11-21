# Every Coin Counts — fiche de conception

Troisième mod de la famille « monde cohérent », après Every Crumb Counts (la nourriture) et TombLoot (le butin des tombeaux). Même recette : plugin SKSE sans ESP, listes modifiées en mémoire au lancement et à chaque chargement, coût nul en jeu, un log qui explique ce qui a été fait.

Rédigée et validée le 2026-11-21 (décisions au § 6).

## 1. L'idée

Dans Skyrim, l'or tombe du ciel : un loup a des septims dans l'estomac, un tombeau scellé avant l'Empire est rempli de pièces à l'effigie des Septim, et un camp de bandits rapporte cinq fois plus quand le joueur est au niveau 25 qu'au niveau 1. **Every Coin Counts donne à chaque pièce une origine** : on trouve de l'or chez ceux qui en ont l'usage, en quantité qui dépend de qui ils sont, pas du niveau du joueur.

Avec Every Crumb Counts (la nourriture rare) et RoleRim (les prix qui bougent), l'or devient une ressource qu'on gagne, pas un bruit de fond.

## 2. Ce que fait le jeu de base (relevé de Skyrim.esm)

174 listes nivelées donnent de l'or (67 directement, 107 par leurs sous-listes), utilisées par 3 542 PNJ et 661 coffres.

| Constat | Détail |
|---|---|
| **Les animaux ont de l'or** | 25 objets de mort d'animaux et de créatures (`DeathItemWolf`, `…Bear`, `…Skeever`, `…MudCrab`, `…Horse`, `…Chaurus`, `…Troll`, `…FrostbiteSpider`…) contiennent `LootSmallTreasure10` : 10 % de chance d'avoir 1 à 9 pièces. |
| **Les géants et les dragons portent des bourses** | `LootGiantGold` : 100 à 300 pièces sur un géant. `LootDragonGold` : 100 à 300 pièces à la mort d'un dragon, plus de la petite monnaie. |
| **Les draugr et les tombeaux ont des septims** | `DeathItemDraugrGold` (pièces sur les draugr), `LootDraugrGold` / `LootDraugrGoldBoss01` : 50 à 250 pièces dans les coffres de crypte. La pièce porte le nom des Septim (IIe ère) dans des tombeaux de l'ère Méréthique. Idem dans les ruines dwemer (`LootDwarvenGoldBoss`). |
| **L'or suit le niveau du joueur** | Bandits, Parjures, vampires, nécromanciens, harfreuses, loups-garous, Sombrages : en moyenne 25 pièces au niveau 1, 62 au niveau 20, 75 au niveau 30 (×3). Coffres de chef : 50 → 150 en moyenne (jusqu'à 250). Les mêmes bandits, dans la même grotte, deviennent riches parce que le joueur a progressé. |
| **Les gardes sont fauchés** | `CWSoldier*Gear` : 75 % de chance de n'avoir rien, sinon 1 à 9 pièces. |
| **Les citadins sont déjà hiérarchisés** | Poches « pauvre » (1 à 9), « commun » (environ 10 à 20), « riche » (deux bourses, environ 40). Cohérent, à garder. |
| **Les marchands ont la même bourse partout** | L'or des marchands dépend de leur métier, pas de leur ville : un forgeron de Fortdhiver a autant (1 000) qu'un forgeron de Solitude ; le marchand de Rivebois autant que celui de Blancherive. |

## 2 bis. Relevé dans la liste réelle (2026-11-21, après tous les plugins)

Plugin de relevé lancé deux fois dans le profil complet (12 ms, aucune erreur). Moyennes calculées selon les règles du moteur pour les listes nivelées.

- **243 listes donnent de l'or** (91 directement), dans **664 coffres**. Les mods de la liste en ajoutent 69 ; le Bashed Patch est le dernier à modifier la plupart des objets de mort.
- **Bandits** : `LootBanditGold` sert à 1 743 PNJ (25 → 62 → 75 pièces aux niveaux 1, 20, 30) ; `LootBanditGoldBoss` à 685 (50 → 125 → 150).
- **Dragons** : 105 → 305 (`DeathItemDragon01` et les trois listes de Dragon War), 220 → 620 pour ceux de Dawnguard. **Géants** : 102 → 202 (`DeathItemGiant`, `DLC1DeathItemFrostGiant`). **Rôdeurs** (Solstheim) : 275 → 625. **Ours-garous** : 13. **Prêtres-dragons** : 50 → 250 (`DeathItemDragonPriest`, c'est `LootDraugrGoldBoss01` : relève de TombLoot 1.2).
- **Bêtes** : chevaux (802 PNJ), loups-garous (589), loups, ours, chiens, araignées, trolls, chaurus… environ 0,1 pièce en moyenne par l'objet de mort.
- **La race ne dit pas qui est une bête** : 676 PNJ de race « renard » sont en fait des **gardes et soldats** (race de remplacement, l'apparence vient d'un modèle). Classer par race retirerait l'or des gardes.
- **Créatures-boss des mods** (Vominheim, Hammet's Dungeons, The Brotherhood of Old) : une araignée géante avec 1 000 pièces, un troll, une feu follet, un crabe… avec un trésor **dans leur inventaire**, posé à la main par l'auteur. Ce sont des trésors de boss voulus.

## 3. Ce qui change (chaque bloc peut être coupé dans la config)

**A. Les bêtes n'ont pas de bourse.** On agit sur les **objets de mort** (listes `DeathItem*`), jamais sur la race ni sur l'inventaire :

- les objets de mort des animaux et des créatures sans usage de l'argent (loups, ours, félins, skeevers, crabes, chevaux, chiens, araignées, chaurus, trolls, loups-garous, ours-garous, géants…) perdent leur or ; **le reste de leur contenu est gardé** (une bague avalée, une gemme : le jeu les met parfois dans ces mêmes sous-listes). Technique : la sous-liste qui contient de l'or est remplacée, dans ces objets de mort seulement, par une copie faite au lancement sans l'or ;
- l'**inventaire** des créatures n'est pas touché : c'est là que les auteurs de mods posent le trésor d'un boss ;
- **dragons** : gardent leur or (bloc C : fourchette fixe) ; **prêtres-dragons** : laissés à TombLoot 1.2.

**B. Pas de septims avant les Septim.** Dans les cryptes nordiques et les ruines dwemer, l'or monnayé est remplacé par un trésor de l'époque : lingots et minerai d'or, d'argent ou de bronze dwemer, gemmes, bijoux anciens. Même valeur moyenne, autre forme : il faut le revendre (ou le travailler) pour en tirer des pièces. Sur les draugr eux-mêmes : plus de pièces.

**C. L'or selon le rang, pas selon le niveau du joueur.** Les listes d'or des camps et des ennemis humains ne grimpent plus avec le niveau du joueur. Chaque liste reçoit une fourchette fixe selon le rang de son porteur, par exemple :

| Porteur | Aujourd'hui (niv. 1 → 21+) | Proposé (tous niveaux) |
|---|---|---|
| Corps d'ennemi humain (nécromancien, Parjure…) | 10 → 50, souvent rien | 0 à 30, souvent rien |
| Coffre de camp | 25 → 125 | 20 à 60 |
| Coffre de chef | 50 → 250 | 80 à 200 |
| Soldat de la guerre civile | 0 à 9 | 5 à 25 (la solde) |

Effet : l'or est un peu plus généreux au début, nettement plus rare ensuite. Les montants sont des valeurs de départ, à régler en jeu.

**D. Les marchands selon leur ville** (peut attendre une v2). L'or de chaque marchand dépend aussi de la richesse de sa ville : grandes villes (Solitude, Blancherive, Markarth, Vendeaume, Faillaise) inchangées, petites villes (Épervine, Morthal, Aube-Étoile, Fortdhiver) environ −40 %, villages (Rivebois, Rorikstead, Ivarstead…) environ −60 %. Les caravanes khajiites restent à part. Fait coffre par coffre, comme les coffres de boss de TombLoot.

## 4. Ce qui ne bouge jamais

- L'or posé à la main, les récompenses de quête (`LvlQuestReward*`, `FavorReward*`), la Guilde des voleurs, la Confrérie noire.
- Les atouts : Touche d'or, Chance impériale, Maître marchand, Investisseur.
- Les poches des citadins (déjà hiérarchisées) et les bourses des enfants.
- Les prix : c'est le rôle de RoleRim.

## 5. Technique

- Même architecture que TombLoot : tables « liste d'origine → liste de remplacement » dans un JSON commenté, listes faites au lancement, restauration avant chaque nouvelle application, rapport dans le log (combien d'or un coffre ou un PNJ type peut donner, avant et après).
- Coût : quelques millisecondes au lancement, rien en jeu, rien dans la sauvegarde. Retirer le mod rend l'or vanilla au prochain remplissage des coffres.
- Compatibilité de ta liste : **Open World Loot** (il passe la petite monnaie de 10 % à 50 % de chance de rien : gardé), **RoleRim** (prix et services, aucune liste d'or touchée : complémentaire), **Every Crumb Counts** et **TombLoot** (aucun recouvrement ; le bloc B pourrait aussi vivre dans TombLoot, voir question 2), **DynamicContainerLoot** (à vérifier, comme pour TombLoot), **Steal off Scoundrels** (aucun effet sur les quantités).

## 6. Décisions (2026-11-21, validées par l'utilisateur)

1. **Créatures (bloc A)** : les **dragons gardent leur or** (le trésor amassé), dans une fourchette fixe (bloc C). Les **géants n'ont plus d'or sur eux** ; le **coffre de leur camp en garde** (les affaires des voyageurs écrasés).
2. **Tombeaux (bloc B)** : **pas dans ce mod**. Il va dans **TombLoot 1.2** : septims remplacés par des lingots, du minerai et des gemmes de même valeur moyenne. Every Coin Counts ne touche à aucune liste d'or des tombeaux.
3. **Montants (bloc C)** : **rareté douce**, environ −30 % sur une partie entière, réglable dans la config.
4. **Marchands (bloc D)** : **v2**, après avoir vu en jeu l'effet des blocs A et C.

**v1 = blocs A et C.**

## 7. Étapes

1. **Relevé** dans ta liste réelle (après tous les plugins) : un log seul, sans rien changer.
2. Bloc A (créatures) : test en jeu sur quelques loups, ours et un géant.
3. Bloc C (rang et non niveau, rareté douce) : test à deux niveaux de joueur sur un même camp.
4. Publication : même chaîne que TombLoot (GPL, GitHub, Nexus).
5. Plus tard : bloc D (marchands) en v2 ; bloc B dans TombLoot 1.2.
