#include <stdio.h>
#include <string.h>
#include "md5.h"

// On suppose que nos mots de passe sont composés seulement de minuscules et de chiffres
#define CHARSET_LENGTH 36
char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";

// Longuer maximale des mots de passe
#define MAX_LENGTH 6

// convertit une chaîne hexadécimale de 32 caractères (le hash cible) en 16 octets
// renvoie 1 en cas de succès, 0 si la chaîne n'est pas un hash MD5 valide
int parse_hash(const char *hex, uint8_t *target) {
	int i;
	if (strlen(hex) != 32)
		return 0;
	for (i = 0; i < 16; i++)
		if (sscanf(hex + 2 * i, "%2hhx", &target[i]) != 1)
			return 0;
	return 1;
}


// génère recursivement tous les mots de longueur <= max_length
// calcule le hash MD5 pour chacun des mots générés et le compare avec le hash cible
// renvoie 1 en cas de correspondence et 0 si aucune correspondence n'est trouvée
int crack(char *password, int current_length, int max_length, uint8_t *target, uint8_t *digest) {
	int i;
	md5sum(password, current_length, digest);
	if (memcmp(digest, target, 16) == 0) {
		password[current_length] = '\0';
		return 1;
	}

	// affichage de la progression, peut-être inutile dans la version parallèle où
	// le maître se chargera d'afficher la progression
	if (current_length == 2) {
		fprintf(stderr, "%c%c\n", password[0], password[1]);
	}

	if (current_length == max_length)
		return 0;
	for (i = 0; i < CHARSET_LENGTH; i++) {
		password[current_length] = charset[i];
		if (crack(password, current_length + 1, max_length, target, digest))
			return 1;
	}
	return 0;
}


int main(int argc, char const *argv[]) {
	char password[MAX_LENGTH + 1];
	uint8_t target[16];
	uint8_t digest[16];
	int cracked;

	if (argc != 2) {
		fprintf(stderr, "Usage : %s <hash_md5>\n", argv[0]);
		return 1;
	}
	if (!parse_hash(argv[1], target)) {
		fprintf(stderr, "Hash invalide : attendu 32 caractères hexadécimaux\n");
		return 1;
	}

	cracked = crack(password, 0, MAX_LENGTH, target, digest);
	if (cracked)
		printf("Le mot de passe est %s\n", password);
	else
		printf("Aucun mot de passe ne correspond\n");
	return 0;
}
