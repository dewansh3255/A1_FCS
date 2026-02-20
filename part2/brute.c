#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LEN 256
#define DB_FILE "users.db"

// Simulate password check (reads from same DB file)
int check_password(const char *username, const char *try_pass) {
    FILE *f = fopen(DB_FILE, "r");
    if (!f) return 0;
    char u[MAX_LEN], p[MAX_LEN];
    while (fscanf(f, "%255s %255s", u, p) == 2) {
        if (strcmp(u, username) == 0) {
            fclose(f);
            return strcmp(p, try_pass) == 0;
        }
    }
    fclose(f);
    return 0;
}

// Brute force: tries all lowercase alpha combos up to max_len
int brute_force(const char *username, int max_len) {
    char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    int cs = strlen(charset);
    char attempt[MAX_LEN];
    long long count = 0;

    for (int len = 1; len <= max_len; len++) {
        // Use counter-based generation
        long long total = 1;
        for (int i = 0; i < len; i++) total *= cs;
        for (long long n = 0; n < total; n++) {
            long long tmp = n;
            for (int i = len - 1; i >= 0; i--) {
                attempt[i] = charset[tmp % cs];
                tmp /= cs;
            }
            attempt[len] = '\0';
            count++;
            if (count % 100000 == 0) {
                printf("[brute] Trying: %s\r", attempt);
                fflush(stdout);
            }
            if (check_password(username, attempt)) {
                printf("\n[success] Password found: %s (after %lld attempts)\n", attempt, count);
                return 1;
            }
        }
    }
    printf("\n[failed] Password not found in %lld attempts\n", count);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <username> [max_password_length]\n", argv[0]);
        return 1;
    }
    int max_len = (argc >= 3) ? atoi(argv[2]) : 4;
    printf("[brute] Starting brute force attack on user: %s (max len: %d)\n", argv[1], max_len);
    brute_force(argv[1], max_len);
    return 0;
}