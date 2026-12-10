# Rendu

**Hash attribué:** `4b76e078e9df24d2da36e4e288ce36a8`

**Mot de passe trouvé:** `zboub`

## Temps d'exécution

| Version | Nombre de processus | Temps |
|---|---:|---|
| Séquentielle | 1 | 582,165 s |
| MPI | 2 | À mesurer |
| MPI | 4 | À mesurer |
| MPI | 8 | À mesurer |

## Conclusion

Ce TP m'a permis de comprendre comment utiliser MPI pour répartir une recherche de mots de passe entre plusieurs processus. J'ai réussi à retrouver le mot de passe `zboub` à partir de son empreinte MD5. La version parallèle permet de partager le travail et peut réduire le temps de calcul. J'ai également appris à utiliser les communications entre processus avec MPI.