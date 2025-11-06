#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_VEHICLES 100
#define REG_LEN 20
#define NAME_LEN 50

typedef struct Vehicle {
    char regNo[REG_LEN];
    char owner[NAME_LEN];
    int slotId; // -1 => waiting, -2 => temporarily moved
} Vehicle;

// ---------- Global Parking System ----------
int capacity;
int *freeSlots;             // 1 = free, 0 = occupied
char **slots;               // slot[i] stores regNo
Vehicle waitingQueue[MAX_VEHICLES];
int front = 0, rear = 0;    // waiting queue pointers
Vehicle tempStack[MAX_VEHICLES];
int top = -1;               // stack pointer
Vehicle vehicles[MAX_VEHICLES]; // tracking all vehicles
int vehicleCount = 0;

// ---------- Helper Functions ----------

int isSlotFree() {
    for (int i = 1; i <= capacity; i++)
        if (freeSlots[i]) return 1;
    return 0;
}

int getSmallestFreeSlot() {
    for (int i = 1; i <= capacity; i++)
        if (freeSlots[i]) return i;
    return -1;
}

Vehicle* findVehicle(char *regNo) {
    for (int i = 0; i < vehicleCount; i++) {
        if (strcmp(vehicles[i].regNo, regNo) == 0)
            return &vehicles[i];
    }
    return NULL;
}

void removeVehicleRecord(char *regNo) {
    for (int i = 0; i < vehicleCount; i++) {
        if (strcmp(vehicles[i].regNo, regNo) == 0) {
            for (int j = i; j < vehicleCount - 1; j++)
                vehicles[j] = vehicles[j + 1];
            vehicleCount--;
            return;
        }
    }
}

void enqueue(Vehicle v) {
    if ((rear + 1) % MAX_VEHICLES == front) {
        printf("[ERROR] Waiting queue full!\n");
        return;
    }
    waitingQueue[rear] = v;
    rear = (rear + 1) % MAX_VEHICLES;
}

int dequeue(Vehicle *v) {
    if (front == rear) return 0;
    *v = waitingQueue[front];
    front = (front + 1) % MAX_VEHICLES;
    return 1;
}

void push(Vehicle v) {
    if (top == MAX_VEHICLES - 1) return;
    tempStack[++top] = v;
}

int pop(Vehicle *v) {
    if (top < 0) return 0;
    *v = tempStack[top--];
    return 1;
}

// ---------- Core Operations ----------

void enterVehicle(char *regNo, char *owner) {
    if (findVehicle(regNo)) {
        printf("[WARN] Vehicle already exists: %s\n", regNo);
        return;
    }

    Vehicle v;
    strcpy(v.regNo, regNo);
    strcpy(v.owner, owner);

    if (isSlotFree()) {
        int slot = getSmallestFreeSlot();
        freeSlots[slot] = 0;
        slots[slot] = strdup(regNo);
        v.slotId = slot;
        vehicles[vehicleCount++] = v;
        printf("[PARKED] %s -> Slot %d (%s)\n", regNo, slot, owner);
    } else {
        v.slotId = -1;
        enqueue(v);
        vehicles[vehicleCount++] = v;
        printf("[WAITING] Parking full — added to waiting queue: %s (%s)\n", regNo, owner);
    }
}

void exitVehicle(char *regNo) {
    Vehicle *v = findVehicle(regNo);
    if (!v) {
        printf("[ERROR] Vehicle not found: %s\n", regNo);
        return;
    }

    if (v->slotId == -1) { // waiting queue removal
        int found = 0;
        int n = (rear - front + MAX_VEHICLES) % MAX_VEHICLES;
        Vehicle tempArr[n];
        int newRear = 0;

        for (int i = 0; i < n; i++) {
            Vehicle w = waitingQueue[(front + i) % MAX_VEHICLES];
            if (strcmp(w.regNo, regNo) == 0) found = 1;
            else tempArr[newRear++] = w;
        }
        front = 0; rear = newRear;
        for (int i = 0; i < newRear; i++) waitingQueue[i] = tempArr[i];

        removeVehicleRecord(regNo);
        printf(found ? "[REMOVED] From waiting queue: %s\n" : "[INFO] Was not in queue: %s\n", regNo);
        return;
    }

    int leavingSlot = v->slotId;
    printf("[EXIT] Vehicle leaving: %s from slot %d\n", regNo, leavingSlot);

    // Move blocking cars (after leavingSlot)
    for (int i = capacity; i > leavingSlot; i--) {
        if (slots[i] != NULL) {
            Vehicle *mv = findVehicle(slots[i]);
            free(slots[i]);
            slots[i] = NULL;
            mv->slotId = -2;
            push(*mv);
            freeSlots[i] = 1;
            printf("  [MOVE-OUT] %s from slot %d\n", mv->regNo, i);
        }
    }

    // Free the slot of leaving car
    free(slots[leavingSlot]);
    slots[leavingSlot] = NULL;
    freeSlots[leavingSlot] = 1;
    removeVehicleRecord(regNo);
    printf("  [FREED] Slot %d\n", leavingSlot);

    // Move back cars
    Vehicle back;
    while (pop(&back)) {
        int orig = back.slotId;
        int freeSlot = getSmallestFreeSlot();
        if (freeSlot == -1) {
            printf("  [ERROR] No free slot for %s\n", back.regNo);
            continue;
        }
        freeSlots[freeSlot] = 0;
        slots[freeSlot] = strdup(back.regNo);
        back.slotId = freeSlot;
        vehicles[vehicleCount++] = back;
        printf("  [MOVE-BACK] %s -> Slot %d\n", back.regNo, freeSlot);
    }

    // Assign waiting queue cars
    while (isSlotFree()) {
        Vehicle next;
        if (!dequeue(&next)) break;
        int slot = getSmallestFreeSlot();
        freeSlots[slot] = 0;
        slots[slot] = strdup(next.regNo);
        next.slotId = slot;
        vehicles[vehicleCount++] = next;
        printf("  [ASSIGNED] From waiting queue: %s -> Slot %d (%s)\n",
               next.regNo, slot, next.owner);
    }
}

void findVehicleByReg(char *regNo) {
    Vehicle *v = findVehicle(regNo);
    if (!v) {
        printf("[NOT FOUND] %s\n", regNo);
        return;
    }
    if (v->slotId == -1)
        printf("[FOUND] Waiting queue: %s | %s | Waiting\n", v->regNo, v->owner);
    else if (v->slotId == -2)
        printf("[FOUND] Temporarily moved: %s | %s\n", v->regNo, v->owner);
    else
        printf("[FOUND] %s | %s | Slot %d\n", v->regNo, v->owner, v->slotId);
}

void displayStatus() {
    printf("\n--- Parking Status ---\n");
    for (int i = 1; i <= capacity; i++) {
        printf("Slot %2d : %s\n", i, (slots[i] == NULL ? "[Empty]" : slots[i]));
    }
    printf("Free slots: ");
    for (int i = 1; i <= capacity; i++)
        if (freeSlots[i]) printf("%d ", i);
    printf("\nWaiting queue:\n");
    if (front == rear) printf("  [Empty]\n");
    else {
        int n = (rear - front + MAX_VEHICLES) % MAX_VEHICLES;
        for (int i = 0; i < n; i++) {
            Vehicle w = waitingQueue[(front + i) % MAX_VEHICLES];
            printf("  %s | %s\n", w.regNo, w.owner);
        }
    }
    printf("----------------------\n\n");
}

// ---------- Main Program ----------

int main() {
    printf("Enter parking capacity (positive integer): ");
    scanf("%d", &capacity);
    while (capacity <= 0) {
        printf("Please enter a positive integer: ");
        scanf("%d", &capacity);
    }

    freeSlots = calloc(capacity + 1, sizeof(int));
    slots = calloc(capacity + 1, sizeof(char*));
    for (int i = 1; i <= capacity; i++) freeSlots[i] = 1;

    printf("Smart Parking Manager started with capacity = %d.\n", capacity);

    while (1) {
        printf("\nMenu: 1-Enter 2-Exit 3-Find 4-Status 5-Quit\nChoice: ");
        int ch;
        scanf("%d", &ch);
        getchar(); // clear newline

        if (ch == 1) {
            char reg[REG_LEN], owner[NAME_LEN];
            printf("Registration No: ");
            fgets(reg, REG_LEN, stdin); reg[strcspn(reg, "\n")] = 0;
            printf("Owner Name: ");
            fgets(owner, NAME_LEN, stdin); owner[strcspn(owner, "\n")] = 0;
            enterVehicle(reg, owner);
        } else if (ch == 2) {
            char reg[REG_LEN];
            printf("Registration No to exit: ");
            fgets(reg, REG_LEN, stdin); reg[strcspn(reg, "\n")] = 0;
            exitVehicle(reg);
        } else if (ch == 3) {
            char reg[REG_LEN];
            printf("Registration No to find: ");
            fgets(reg, REG_LEN, stdin); reg[strcspn(reg, "\n")] = 0;
            findVehicleByReg(reg);
        } else if (ch == 4) {
            displayStatus();
        } else if (ch == 5) {
            printf("Exiting. Bye.\n");
            break;
        } else {
            printf("Invalid choice. Try again.\n");
        }
    }

    // Free memory
    for (int i = 1; i <= capacity; i++)
        if (slots[i]) free(slots[i]);
    free(freeSlots);
    free(slots);

    return 0;
}
