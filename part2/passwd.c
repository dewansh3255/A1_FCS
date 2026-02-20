#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define MAX_USERS 100
#define MAX_LEN 256
#define DB_FILE "users.db"

typedef struct {
    char username[MAX_LEN];
    char password[MAX_LEN];
} User;

// Read password with star masking
void read_password(char *buf, int maxlen, int show_stars) {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int i = 0;
    char c;
    while (i < maxlen - 1) {
        c = getchar();
        if (c == '\n' || c == '\r') break;
        if (c == 127 || c == '\b') { // backspace
            if (i > 0) {
                i--;
                if (show_stars) printf("\b \b");
                fflush(stdout);
            }
        } else {
            buf[i++] = c;
            if (show_stars) { printf("*"); fflush(stdout); }
        }
    }
    buf[i] = '\0';
    printf("\n");

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

int load_user(const char *username, User *user) {
    FILE *f = fopen(DB_FILE, "r");
    if (!f) return 0;
    while (fscanf(f, "%255s %255s", user->username, user->password) == 2) {
        if (strcmp(user->username, username) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int user_exists(const char *username) {
    User u;
    return load_user(username, &u);
}

void save_user(const char *username, const char *password) {
    FILE *f = fopen(DB_FILE, "a");
    if (!f) { fprintf(stderr, "[error] Cannot open database\n"); exit(1); }
    fprintf(f, "%s %s\n", username, password);
    fclose(f);
}

void register_user() {
    char username[MAX_LEN], password[MAX_LEN];
    printf("Enter Username: ");
    scanf("%255s", username);
    getchar();
    if (user_exists(username)) {
        printf("[error] User already registered\n");
        return;
    }
    printf("Enter Password: ");
    read_password(password, MAX_LEN, 0);
    save_user(username, password);
    printf("[success] User registered\n");
}

void authenticate_user() {
    char username[MAX_LEN], password[MAX_LEN];
    User user;
    printf("Enter Username: ");
    scanf("%255s", username);
    getchar();
    if (!load_user(username, &user)) {
        printf("[error] User not registered\n");
        return;
    }
    printf("Enter Password: ");
    read_password(password, MAX_LEN, 1);
    if (strcmp(password, user.password) == 0) {
        printf("[success] Authenticated\n");
    } else {
        printf("[error] Wrong password\n");
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s -r (register) | -a (authenticate)\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "-r") == 0) {
        register_user();
    } else if (strcmp(argv[1], "-a") == 0) {
        authenticate_user();
    } else {
        printf("Unknown option: %s\n", argv[1]);
        return 1;
    }
    return 0;
}