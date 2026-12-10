
#include <stdio.h>
#include <string.h>
#include <mpi.h>
#include "md5.h"

#define CHARSET_LENGTH 36
#define MAX_LENGTH 6
#define PREFIX_LENGTH 2

char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";

#define TAG_TASK 1
#define TAG_FOUND 2
#define TAG_DONE 3
#define TAG_STOP 4

int parse_hash(const char* hex, uint8_t* target) {
    if (strlen(hex) != 32) return 0;
    for (int i = 0; i < 16; i++)
        if (sscanf(hex + 2 * i, "%2hhx", &target[i]) != 1)
            return 0;
    return 1;
}

int crack(char* password, int len, int max,
    uint8_t* target, uint8_t* digest) {
    md5sum(password, len, digest);

    if (memcmp(digest, target, 16) == 0) {
        password[len] = '\0';
        return 1;
    }

    if (len == max) return 0;

    for (int i = 0; i < CHARSET_LENGTH; i++) {
        password[len] = charset[i];
        if (crack(password, len + 1, max, target, digest))
            return 1;
    }
    return 0;
}

void worker(int rank, uint8_t* target) {
    char password[MAX_LENGTH + 1] = { 0 };
    uint8_t digest[16];
    int task;

    while (1) {
        MPI_Status status;
        MPI_Recv(&task, 1, MPI_INT, 0, MPI_ANY_TAG,
            MPI_COMM_WORLD, &status);

        if (status.MPI_TAG == TAG_STOP) break;

        password[0] = charset[task / CHARSET_LENGTH];
        password[1] = charset[task % CHARSET_LENGTH];

        if (crack(password, 2, MAX_LENGTH, target, digest)) {
            MPI_Send(password, MAX_LENGTH + 1, MPI_CHAR,
                0, TAG_FOUND, MPI_COMM_WORLD);
            break;
        }

        MPI_Send(password, MAX_LENGTH + 1, MPI_CHAR,
            0, TAG_DONE, MPI_COMM_WORLD);
    }
}

void master(int size) {
    int total = CHARSET_LENGTH * CHARSET_LENGTH;
    int next = 0, busy = 0, found = 0;
    char result[MAX_LENGTH + 1];

    for (int r = 1; r < size; r++) {
        if (next < total) {
            MPI_Send(&next, 1, MPI_INT, r, TAG_TASK, MPI_COMM_WORLD);
            next++;
            busy++;
        }
        else {
            int dummy = 0;
            MPI_Send(&dummy, 1, MPI_INT, r, TAG_STOP, MPI_COMM_WORLD);
        }
    }

    while (busy > 0) {
        MPI_Status status;
        MPI_Recv(result, MAX_LENGTH + 1, MPI_CHAR,
            MPI_ANY_SOURCE, MPI_ANY_TAG,
            MPI_COMM_WORLD, &status);

        int source = status.MPI_SOURCE;
        busy--;

        if (status.MPI_TAG == TAG_FOUND) {
            found = 1;
            printf("Mot de passe trouve : %s\n", result);
        }

        if (!found && next < total) {
            MPI_Send(&next, 1, MPI_INT, source, TAG_TASK, MPI_COMM_WORLD);
            next++;
            busy++;
        }
        else {
            int dummy = 0;
            MPI_Send(&dummy, 1, MPI_INT, source, TAG_STOP, MPI_COMM_WORLD);
        }
    }

    if (!found) printf("Aucun mot de passe trouve.\n");
}

int main(int argc, char** argv) {
    int rank, size;
    uint8_t target[16];

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc != 2 || !parse_hash(argv[1], target)) {
        if (rank == 0)
            fprintf(stderr, "Usage : %s <hash_md5>\n", argv[0]);
        MPI_Finalize();
        return 1;
    }

    if (size < 2) {
        if (rank == 0)
            fprintf(stderr, "Il faut au moins 2 processus MPI.\n");
        MPI_Finalize();
        return 1;
    }

    if (rank == 0) master(size);
    else worker(rank, target);

    MPI_Finalize();
    return 0;
}
