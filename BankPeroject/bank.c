#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX 100
#define LIMIT 1000000000L
#define FILE_NAME "accounts_v2.dat"

struct Account {
    int number;
    char name[50];
    long balance;           /* whole rupees */
    int pin;
};

struct Account acc[MAX];
int count = 0;

/* Reads one whole line and returns it as a number (-1 if invalid) */
long readNumber(const char *prompt) {
    char line[100];
    char *end;
    printf("%s", prompt);
    if (!fgets(line, sizeof line, stdin)) exit(0);
    long value = strtol(line, &end, 10);
    if (end == line || (*end != '\n' && *end != '\0')) return -1;
    if (value < 0 || value > LIMIT) return -1;
    return value;
}

void load(void) {
    FILE *f = fopen(FILE_NAME, "rb");
    if (!f) return;         /* first run: no file yet */
    while (count < MAX && fread(&acc[count], sizeof acc[0], 1, f) == 1)
        count++;
    fclose(f);
}

void save(void) {
    FILE *f = fopen(FILE_NAME, "wb");
    if (!f) { printf("Could not save data!\n"); return; }
    fwrite(acc, sizeof acc[0], count, f);
    fclose(f);
}

struct Account *findAccount(void) {
    long n = readNumber("Account number: ");
    for (int i = 0; i < count; i++)
        if (acc[i].number == n) return &acc[i];
    printf("Account not found.\n");
    return NULL;
}

/* Adds one line to history.txt */
void record(int number, const char *type, long amount) {
    FILE *f = fopen("history.txt", "a");
    if (!f) return;
    char when[30];
    time_t now = time(NULL);
    strftime(when, sizeof when, "%d-%m-%Y %H:%M", localtime(&now));
    fprintf(f, "%d|%s | %s | Rs %ld\n", number, when, type, amount);
    fclose(f);
}

struct Account *login(void) {
    struct Account *a = findAccount();
    if (!a) return NULL;
    if (readNumber("PIN: ") != a->pin) { printf("Wrong PIN.\n"); return NULL; }
    return a;
}

void createAccount(void) {
    if (count == MAX) { printf("Bank is full.\n"); return; }
    struct Account a = {0};
    a.number = 1001 + count;
    printf("Your name: ");
    if (scanf(" %49[^\n]", a.name) != 1) exit(0);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
    long amount = readNumber("Opening deposit: ");
    if (amount < 0) { printf("Invalid amount.\n"); return; }
    long pin = readNumber("Set a 4-digit PIN (1000-9999): ");
    if (pin < 1000 || pin > 9999) { printf("Invalid PIN.\n"); return; }
    a.pin = (int)pin;
    a.balance = amount;
    acc[count++] = a;
    save();
    record(a.number, "Opening", amount);
    printf("Account created. Number: %d\n", a.number);
}

void transaction(int isDeposit) {
    struct Account *a = login();
    if (!a) return;
    long amount = readNumber("Amount: ");
    if (amount <= 0) { printf("Invalid amount.\n"); return; }
    if (isDeposit && amount > LIMIT - a->balance) { printf("Balance limit exceeded.\n"); return; }
    if (!isDeposit && amount > a->balance) { printf("Insufficient balance.\n"); return; }
    a->balance += isDeposit ? amount : -amount;
    save();
    record(a->number, isDeposit ? "Deposit" : "Withdraw", amount);
    printf("Done. New balance: Rs %ld\n", a->balance);
}

void showAccount(void) {
    struct Account *a = login();
    if (a) printf("Name: %s\nBalance: Rs %ld\n", a->name, a->balance);
}

void transfer(void) {
    printf("-- From --\n");
    struct Account *from = login();
    if (!from) return;
    printf("-- To --\n");
    struct Account *to = findAccount();
    if (!to) return;
    if (to == from) { printf("Same account.\n"); return; }
    long amount = readNumber("Amount: ");
    if (amount <= 0 || amount > from->balance || amount > LIMIT - to->balance) {
        printf("Transfer not possible.\n");
        return;
    }
    from->balance -= amount;
    to->balance += amount;
    save();
    record(from->number, "Sent", amount);
    record(to->number, "Received", amount);
    printf("Transfer done. Your balance: Rs %ld\n", from->balance);
}

void showHistory(void) {
    struct Account *a = login();
    if (!a) return;
    FILE *f = fopen("history.txt", "r");
    if (!f) { printf("No history yet.\n"); return; }
    char line[150];
    int n, start;
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%d|%n", &n, &start) == 1 && n == a->number)
            printf("%s", line + start);
    fclose(f);
}

int main(void) {
    load();
    while (1) {
        printf("\n1. Create account\n2. Deposit\n3. Withdraw\n4. Check balance\n5. Transfer\n6. History\n7. Exit\n");
        switch (readNumber("Choice: ")) {
            case 1: createAccount(); break;
            case 2: transaction(1); break;
            case 3: transaction(0); break;
            case 4: showAccount(); break;
            case 5: transfer(); break;
            case 6: showHistory(); break;
            case 7: return 0;
            default: printf("Invalid choice.\n");
        }
    }
}