# Publier Every Coin Counts sur Nexus Mods

Même chaîne que TombLoot (`G:\Skyrim\TombLoot\PUBLISHING.md`). Tout ce qui va sur Nexus est en anglais ; le texte prêt est dans `NEXUS_PAGE.txt`.

## Faits vérifiés (2026-11-21)

- **Testé** sur Skyrim AE **1.6.1170** (Steam) :
  - liste complète de l'auteur (profil MO2 « Skyrim SSE », 789 mods : Open World Loot, RoleRim, Dragon War, Diverse Werewolves, Vominheim, Bashed Patch…) : relevé et application lus dans le log (41 objets de mort sans or, 20 listes par rang, 2 ms, aucune erreur) ;
  - profil minimal « Création Kit » (Address Library, SKSE, USSEP FR, mods de dev) : géants tués sans or ; bandits `EncBandit06Melee1HKhajiitM` tués aux niveaux 1 et 40, bourse parmi 15/27/39/50/62 plus la petite monnaie (`LootGoldChange`, non touchée).
- **Pas testé** : SE 1.5.97, autres versions AE, VR (non pris en charge). MorrowLoot Ultimate jamais lancé avec ce mod.
- **Dépendances** : SKSE64, Address Library. Aucun ESP, aucun script, rien dans la sauvegarde.
- **Licence** : GPL-3.0-or-later (imposée par CommonLibSSE-NG v13). `COPYING`, `THIRD_PARTY_LICENSES.txt`.

## Construire les archives

Commiter d'abord (l'archive source vient du dernier commit), puis :

```
cmake --build --preset release --target package_mod
cmake --build --preset release --target package_source
```

→ `G:/Skyrim/_build/EveryCoinCounts/EveryCoinCounts-<version>.zip` et `-source.zip`. La version vient de `project(... VERSION ...)` dans `CMakeLists.txt`.

## Étapes

1. Relire `NEXUS_PAGE.txt`, régler les lignes `[À VÉRIFIER]`.
2. Créer la page, téléverser l'archive (Main file). La source est sur GitHub.
3. Pour chaque version : étiquette git `v<version>` poussée sur https://github.com/Narziel/EveryCoinCounts.

## Support

Demander les lignes `[Beasts]` et `[Rank]` de `EveryCoinCounts.log` : elles disent quels objets de mort et quelles listes ont été changés.
