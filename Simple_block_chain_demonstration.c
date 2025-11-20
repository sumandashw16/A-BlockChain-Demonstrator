#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct Block {
    int index;
    char data[100];
    char timestamp[30];
    char prevHash[100];
    char hash[100];
    struct Block *next;
} Block;

Block *head = NULL;

void simpleHash(const char *input, char *output) {
    unsigned long hash = 5381;
    int c;
    while ((c = *input++))
        hash = ((hash << 5) + hash) + c;
    sprintf(output, "%lx", hash);
}

void getTimeStamp(char *buffer) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buffer, 30, "%Y-%m-%d %H:%M:%S", tm_info);
}

Block* createBlock(const char *data, const char *prevHash, int index) {
    Block *newBlock = (Block*)malloc(sizeof(Block));
    newBlock->index = index;
    strncpy(newBlock->data, data, sizeof(newBlock->data)-1);
    newBlock->data[sizeof(newBlock->data)-1] = '\0';
    getTimeStamp(newBlock->timestamp);
    strncpy(newBlock->prevHash, prevHash, sizeof(newBlock->prevHash)-1);
    newBlock->prevHash[sizeof(newBlock->prevHash)-1] = '\0';
    char input[512];
    snprintf(input, sizeof(input), "%d|%s|%s|%s", index, newBlock->data, newBlock->timestamp, prevHash);
    simpleHash(input, newBlock->hash);
    newBlock->next = NULL;
    return newBlock;
}

void addBlock(const char *data) {
    if (head == NULL) {
        head = createBlock(data, "0", 0);
    } else {
        Block *temp = head;
        while (temp->next != NULL) temp = temp->next;
        Block *newBlock = createBlock(data, temp->hash, temp->index + 1);
        temp->next = newBlock;
    }
}

int validateChain() {
    if (head == NULL) return -1;
    Block *prev = head;
    Block *cur = head->next;
    while (cur != NULL) {
        if (strcmp(cur->prevHash, prev->hash) != 0) {
            return cur->index;
        }
        prev = cur;
        cur = cur->next;
    }
    return -1;
}

void printBlockBox(Block *b, int boxWidth) {
    char line[512];
    printf("+");
    for (int i = 0; i < boxWidth - 2; ++i) printf("-");
    printf("+\n");
    snprintf(line, sizeof(line), " Index: %d", b->index);
    printf("| %-*s |\n", boxWidth - 4, line);
    snprintf(line, sizeof(line), " Timestamp: %s", b->timestamp);
    printf("| %-*s |\n", boxWidth - 4, line);
    printf("|");
    for (int i = 0; i < boxWidth - 2; ++i) printf("-");
    printf("|\n");
    char dataBuf[200];
    strncpy(dataBuf, b->data, sizeof(dataBuf)-1);
    dataBuf[sizeof(dataBuf)-1] = '\0';
    int maxField = boxWidth - 6;
    if ((int)strlen(dataBuf) <= maxField) {
        snprintf(line, sizeof(line), " Data: %s", dataBuf);
        printf("| %-*s |\n", boxWidth - 4, line);
    } else {
        char shortD[128];
        strncpy(shortD, dataBuf, maxField - 3);
        shortD[maxField - 3] = '\0';
        snprintf(line, sizeof(line), " Data: %s...", shortD);
        printf("| %-*s |\n", boxWidth - 4, line);
    }
    char hshort[128], phshort[128];
    if ((int)strlen(b->hash) <= maxField) {
        snprintf(line, sizeof(line), " Hash: %s", b->hash);
        printf("| %-*s |\n", boxWidth - 4, line);
    } else {
        strncpy(hshort, b->hash, maxField - 3);
        hshort[maxField - 3] = '\0';
        snprintf(line, sizeof(line), " Hash: %s...", hshort);
        printf("| %-*s |\n", boxWidth - 4, line);
    }
    if ((int)strlen(b->prevHash) <= maxField) {
        snprintf(line, sizeof(line), " PrevHash: %s", b->prevHash);
        printf("| %-*s |\n", boxWidth - 4, line);
    } else {
        strncpy(phshort, b->prevHash, maxField - 3);
        phshort[maxField - 3] = '\0';
        snprintf(line, sizeof(line), " PrevHash: %s...", phshort);
        printf("| %-*s |\n", boxWidth - 4, line);
    }
    printf("+");
    for (int i = 0; i < boxWidth - 2; ++i) printf("-");
    printf("+\n");
}

void printChain() {
    Block *temp = head;
    if (temp == NULL) {
        printf("\n[Blockchain empty]\n");
        return;
    }
    int boxWidth = 72;
    printf("\n========= BLOCKCHAIN (boxed view) =========\n\n");
    while (temp != NULL) {
        printBlockBox(temp, boxWidth);
        temp = temp->next;
    }
    int bad = validateChain();
    if (bad == -1) {
        printf("\nChain status: \x1b[32mVALID\x1b[0m\n");
    } else {
        printf("\nChain status: \x1b[31mBROKEN\x1b[0m at block index %d\n", bad);
    }
    printf("==========================================\n\n");
}

void alterBlock(int index, const char *newData) {
    Block *temp = head;
    while (temp != NULL && temp->index != index)
        temp = temp->next;
    if (temp == NULL) {
        printf("Invalid index!\n");
        return;
    }
    char oldHash[100];
    strcpy(oldHash, temp->hash);
    strncpy(temp->data, newData, sizeof(temp->data)-1);
    temp->data[sizeof(temp->data)-1] = '\0';
    char input[512];
    snprintf(input, sizeof(input), "%d|%s|%s|%s", temp->index, temp->data, temp->timestamp, temp->prevHash);
    simpleHash(input, temp->hash);
    printf("\n⚠️  Block %d altered.\nOld hash: %s\nNew hash: %s\n", index, oldHash, temp->hash);
    int bad = validateChain();
    if (bad == -1) {
        printf("\nAfter alteration, chain is still VALID.\n");
    } else {
        printf("\nChain alteration detected at block index %d.\n", bad);
        Block *prev = head;
        while (prev != NULL && prev->next != NULL && prev->next->index != bad) prev = prev->next;
        if (prev != NULL && prev->next != NULL) {
            printf("Block %d prevHash (stored): %s\n", bad, prev->next->prevHash);
            printf("Block %d expected prevHash (actual prev hash): %s\n", bad, prev->hash);
        }
    }
}

int main() {
    int choice, index = 0;
    char data[200];
    printf("===== SIMPLE BLOCKCHAIN DEMO (BOXED) =====\n");
    while (1) {
        printf("\n1. Add New User Message\n2. View Blockchain \n3. Alter Block\n4. Validate Chain\n5. Exit\nEnter choice: ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("Please enter a number (1-5).\n");
            continue;
        }
        getchar();
        if (choice == 1) {
            printf("Enter single-word message: ");
            if (!fgets(data, sizeof(data), stdin)) continue;
            data[strcspn(data, "\n")] = 0;
            if (strlen(data) == 0) {
                printf("Empty message, not added.\n");
                continue;
            }
            addBlock(data);
            printf("Block added successfully!\n");
        }
        else if (choice == 2) {
            printChain();
        }
        else if (choice == 3) {
            printf("Enter index to alter: ");
            if (scanf("%d", &index) != 1) {
                while (getchar() != '\n');
                printf("Invalid index input.\n");
                continue;
            }
            getchar();
            printf("Enter new message: ");
            if (!fgets(data, sizeof(data), stdin)) continue;
            data[strcspn(data, "\n")] = 0;
            alterBlock(index, data);
        }
        else if (choice == 4) {
            int bad = validateChain();
            if (bad == -1) printf("\nChain is VALID.\n");
            else printf("\nChain is BROKEN at block index %d.\n", bad);
        }
        else if (choice == 5) {
            printf("Exiting...\n");
            break;
        }
        else {
            printf("Invalid choice!\n");
        }
    }
    Block *cur = head;
    while (cur != NULL) {
        Block *n = cur->next;
        free(cur);
        cur = n;
    }
    return 0;
}
