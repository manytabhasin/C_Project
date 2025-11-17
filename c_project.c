#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_TEXT 5000
#define PASSWORD_FILE "mypassword.txt"
#define INDEX_FILE "diary_dates.txt"
#define EXPORT_FILE "diary_export.txt"

char password[100] = "secret123";
int unsaved = 0;

void load_password() {
    FILE *f = fopen(PASSWORD_FILE, "r");
    if (f) {
        fscanf(f, "%99s", password);
        fclose(f);
    }
}

void save_password() {
    FILE *f = fopen(PASSWORD_FILE, "w");
    if (f) {
        fprintf(f, "%s", password);
        fclose(f);
    }
}

int ask_password() {
    char input[100];
    printf("Hey there! What’s the password? ");
    scanf("%99s", input);
    return strcmp(input, password) == 0;
}

void change_password() {
    char newpass[100], again[100];
    printf("Alright, give me a new password: ");
    scanf("%99s", newpass);
    printf("Please type it again so I know it’s right: ");
    scanf("%99s", again);
    if (strcmp(newpass, again) == 0) {
        strcpy(password, newpass);
        save_password();
        printf("Sweet! Password changed.\n");
    } else {
        printf("Oops! They didn’t match. Password stays the same.\n");
    }
}

void add_to_index(const char* date, const char* title) {
    FILE *f = fopen(INDEX_FILE, "a+");
    char buffer[MAX_TEXT];
    int found = 0;
    rewind(f);
    while (fgets(buffer, sizeof(buffer), f)) {
        char d[20], t[100];
        sscanf(buffer, "%19s %[^\n]", d, t);
        if (strcmp(d, date) == 0) { found = 1; break; }
    }
    if (!found) fprintf(f, "%s %s\n", date, title);
    fclose(f);
}

void list_entries() {
    FILE *f = fopen(INDEX_FILE, "r");
    char date[30], title[100];
    printf("Here are your diary dates and what you called them:\n");
    if (!f) { printf("Looks like you haven’t written anything yet.\n"); return; }
    while (fscanf(f, "%s %[^\n]", date, title) == 2)
        printf("%s - %s\n", date, title);
    fclose(f);
}

void write_entry() {
    char date[20], filename[30], title[100], text[MAX_TEXT];
    printf("What’s today’s date? (YYYY-MM-DD): ");
    scanf("%19s", date); getchar();
    printf("Give your diary entry a short title or tag: ");
    fgets(title, 100, stdin); title[strcspn(title,"\n")]=0;
    sprintf(filename, "%s.txt", date);
    FILE *f = fopen(filename, "w");
    if (!f) { printf("Couldn’t save your diary :( Try again.\n"); return; }
    printf("Write your diary (finish with a line that’s just a dot):\n");
    fprintf(f, "TAG:%s\n", title);
    while (fgets(text, MAX_TEXT, stdin)) {
        if (strcmp(text, ".\n") == 0) break;
        fputs(text, f);
    }
    fclose(f);
    add_to_index(date, title);
    unsaved = 0;
    printf("Entry saved. Well done!\n");
}

void view_summary() {
    char date[20], filename[30], line[MAX_TEXT];
    printf("Which date are you curious about? ");
    scanf("%19s", date);
    sprintf(filename, "%s.txt", date);
    FILE *f = fopen(filename, "r");
    if (!f) { printf("No entry for that date. Try another one.\n"); return; }
    printf("Here's a quick peek at %s:\n", date);
    for (int i = 0; i < 2 && fgets(line, MAX_TEXT, f); i++)
        printf("%s", line);
    fclose(f);
}

void view_full_entry() {
    char date[20], filename[30], line[MAX_TEXT];
    printf("What date do you want to read fully? ");
    scanf("%19s", date);
    sprintf(filename, "%s.txt", date);
    FILE *f = fopen(filename, "r");
    if (!f) { printf("No diary entry for that date.\n"); return; }
    printf("Full entry for %s:\n", date);
    while (fgets(line, MAX_TEXT, f))
        printf("%s", line);
    fclose(f);
}

void edit_entry() {
    unsaved = 1;
    printf("Let's edit your diary entry.\n");
    write_entry();
}

void delete_entry() {
    char date[20], filename[30];
    printf("Which date’s entry shall I delete? ");
    scanf("%19s", date);
    sprintf(filename, "%s.txt", date);
    if (remove(filename) == 0)
        printf("Deleted that entry. Hope you meant to!\n");
    else
        printf("No file found for %s. Nothing deleted.\n", date);
}

void search_in_entry() {
    char date[20], word[100], filename[30], line[MAX_TEXT];
    printf("Which date should I search? ");
    scanf("%19s", date);
    printf("What word should I look for? ");
    scanf("%99s", word);
    sprintf(filename, "%s.txt", date);
    FILE *f = fopen(filename, "r");
    if (!f) { printf("No diary entry for that date.\n"); return; }
    int found = 0;
    while (fgets(line, MAX_TEXT, f)) {
        if (strstr(line, word)) {
            printf("Found the word: %s", line);
            found = 1;
        }
    }
    if (!found) printf("Couldn’t find '%s' in the entry for %s.\n", word, date);
    fclose(f);
}

void export_entries() {
    FILE *idx = fopen(INDEX_FILE, "r");
    FILE *expf = fopen(EXPORT_FILE, "w");
    char date[30], title[100], filename[40], line[MAX_TEXT];
    if (!idx || !expf) {
        printf("I can’t export for some reason.\n");
        return;
    }
    while (fscanf(idx, "%s %[^\n]", date, title) == 2) {
        sprintf(filename, "%s.txt", date);
        FILE *f = fopen(filename, "r");
        if (!f) continue;
        fprintf(expf, "=== Entry for %s (%s) ===\n", date, title);
        while (fgets(line, MAX_TEXT, f))
            fputs(line, expf);
        fprintf(expf, "\n");
        fclose(f);
    }
    fclose(idx);
    fclose(expf);
    printf("Exported all your diary entries into '%s'.\n", EXPORT_FILE);
}

int prompt_save_exit() {
    if (unsaved) {
        char ans;
        printf("You haven't saved your last edit. Ready to exit anyway? (y/n) ");
        scanf(" %c", &ans);
        if (ans != 'y' && ans != 'Y') return 0;
    }
    return 1;
}

int main() {
    int choice;
    load_password();

    printf("Hey! Welcome to your personal diary.\n");
    if (!ask_password()) {
        printf("Ah, wrong password! Come back later.\n");
        return 0;
    }

    do {
        printf("\nChoose what you want to do today:\n");
        printf("1) Write a new entry\n");
        printf("2) Show a quick peek of an entry\n");
        printf("3) Read a full entry\n");
        printf("4) Edit an entry\n");
        printf("5) See all your diary dates and titles\n");
        printf("6) Search for a word inside an entry\n");
        printf("7) Delete an entry\n");
        printf("8) Change your password\n");
        printf("9) Export all your entries\n");
        printf("10) Exit\n");
        printf("Your choice: ");
        scanf("%d", &choice); getchar();

        switch(choice) {
            case 1: write_entry(); break;
            case 2: view_summary(); break;
            case 3: view_full_entry(); break;
            case 4: edit_entry(); break;
            case 5: list_entries(); break;
            case 6: search_in_entry(); break;
            case 7: delete_entry(); break;
            case 8: change_password(); break;
            case 9: export_entries(); break;
            case 10: 
                if (prompt_save_exit()) {
                    printf("Take care! Goodbye!\n");
                } else {
                    choice = 0; // cancel quit
                }
                break;
            default: printf("Hmm, that option is not on the list. Try again.\n");
        }
    } while (choice != 10);
    return 0;
}