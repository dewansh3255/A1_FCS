#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>

#define MAX_USERS 100
#define MAX_LEN 256
#define DB_FILE "users2.db"
#define MAX_ATTEMPTS 5
#define LOCKOUT_TIME 30   // seconds
#define ATTEMPT_FILE "attempts.db"

// --- Same read_password and DB functions as passwd.c ---
void read_password(char *buf, int maxlen, int show_stars) {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    int i = 0; char c;
    while (i < maxlen - 1) {
        c = getchar();
        if (c == '\n' || c == '\r') break;
        if (c == 127 || c == '\b') { if (i > 0) { i--; if (show_stars) printf("\b \b"); fflush(stdout); } }
        else { buf[i++] = c; if (show_stars) { printf("*"); fflush(stdout); } }
    }
    buf[i] = '\0'; printf("\n");
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

int load_user(const char *username, char *pass_out) {
    FILE *f = fopen(DB_FILE, "r");
    if (!f) return 0;
    char u[MAX_LEN], p[MAX_LEN];
    while (fscanf(f, "%255s %255s", u, p) == 2) {
        if (strcmp(u, username) == 0) { strcpy(pass_out, p); fclose(f); return 1; }
    }
    fclose(f); return 0;
}

void save_user(const char *username, const char *password) {
    FILE *f = fopen(DB_FILE, "a");
    fprintf(f, "%s %s\n", username, password); fclose(f);
}

// Attempt tracking: username attempts last_time
typedef struct { char username[MAX_LEN]; int attempts; long last_time; } AttemptRecord;

AttemptRecord get_attempts(const char *username) {
    AttemptRecord rec; strcpy(rec.username, username); rec.attempts = 0; rec.last_time = 0;
    FILE *f = fopen(ATTEMPT_FILE, "r");
    if (!f) return rec;
    char u[MAX_LEN]; int a; long t;
    while (fscanf(f, "%255s %d %ld", u, &a, &t) == 3) {
        if (strcmp(u, username) == 0) { rec.attempts = a; rec.last_time = t; break; }
    }
    fclose(f); return rec;
}

void update_attempts(const char *username, int attempts) {
    // Read all, update this user
    AttemptRecord records[100]; int cnt = 0;
    FILE *f = fopen(ATTEMPT_FILE, "r");
    if (f) {
        char u[MAX_LEN]; int a; long t;
        while (fscanf(f, "%255s %d %ld", u, &a, &t) == 3 && cnt < 100) {
            strcpy(records[cnt].username, u); records[cnt].attempts = a; records[cnt].last_time = t; cnt++;
        }
        fclose(f);
    }
    int found = 0;
    for (int i = 0; i < cnt; i++) {
        if (strcmp(records[i].username, username) == 0) {
            records[i].attempts = attempts; records[i].last_time = (long)time(NULL); found = 1;
        }
    }
    if (!found && cnt < 100) {
        strcpy(records[cnt].username, username); records[cnt].attempts = attempts;
        records[cnt].last_time = (long)time(NULL); cnt++;
    }
    f = fopen(ATTEMPT_FILE, "w");
    if (f) { for (int i = 0; i < cnt; i++) fprintf(f, "%s %d %ld\n", records[i].username, records[i].attempts, records[i].last_time); fclose(f); }
}

void register_user() {
    char username[MAX_LEN], password[MAX_LEN];
    printf("Enter Username: "); scanf("%255s", username); getchar();
    char dummy[MAX_LEN];
    if (load_user(username, dummy)) { printf("[error] User already registered\n"); return; }
    if (strlen(username) < 3) { printf("[error] Username must be >= 3 chars\n"); return; }
    printf("Enter Password: "); read_password(password, MAX_LEN, 0);
    if (strlen(password) < 8) { printf("[error] Password must be >= 8 characters\n"); return; }
    save_user(username, password);
    printf("[success] User registered\n");
}

void authenticate_user() {
    char username[MAX_LEN], password[MAX_LEN];
    printf("Enter Username: "); scanf("%255s", username); getchar();
    char stored[MAX_LEN];
    if (!load_user(username, stored)) { printf("[error] User not registered\n"); return; }
    
    AttemptRecord rec = get_attempts(username);
    long now = (long)time(NULL);
    if (rec.attempts >= MAX_ATTEMPTS) {
        long elapsed = now - rec.last_time;
        if (elapsed < LOCKOUT_TIME) {
            printf("[error] Account locked. Try again in %ld seconds.\n", LOCKOUT_TIME - elapsed);
            return;
        } else {
            // Reset after lockout period
            update_attempts(username, 0); rec.attempts = 0;
        }
    }

    // Artificial delay to slow brute force
    sleep(1);

    printf("Enter Password: "); read_password(password, MAX_LEN, 1);
    if (strcmp(password, stored) == 0) {
        update_attempts(username, 0);
        printf("[success] Authenticated\n");
    } else {
        int new_attempts = rec.attempts + 1;
        update_attempts(username, new_attempts);
        printf("[error] Wrong password (%d/%d attempts)\n", new_attempts, MAX_ATTEMPTS);
        if (new_attempts >= MAX_ATTEMPTS)
            printf("[warning] Account locked for %d seconds\n", LOCKOUT_TIME);
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) { printf("Usage: %s -r | -a\n", argv[0]); return 1; }
    if (strcmp(argv[1], "-r") == 0) register_user();
    else if (strcmp(argv[1], "-a") == 0) authenticate_user();
    else { printf("Unknown option\n"); return 1; }
    return 0;
}