/*
 * ====================================================================
 *  Hotel Management System
 *  Course  : CSC113 Programming Fundamentals Lab (C)
 *  Type    : Console-based, menu-driven application
 * --------------------------------------------------------------------
 *  What it does:
 *    - Shows all rooms and which rooms are free / occupied
 *    - Check-in a guest (books a room) and check-out with a bill
 *    - Extends a stay, searches and sorts bookings
 *    - Calculates bill: room charges + services - discount + tax
 *    - Summary report: occupancy, revenue, rooms by type
 *    - Saves everything in two text files (rooms.txt, bookings.txt)
 *
 *  C concepts used (so you can explain them in the viva):
 *    struct, 1D array, 2D array, strings, functions, pointers,
 *    recursion, bubble sort, file handling, switch, loops
 *
 *  Compile :  gcc hotel_management.c -o hotel_management
 *  Run     :  ./hotel_management        (Windows: hotel_management.exe)
 * ====================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------------------- Constants ---------------------------- */
#define MAX_ROOMS      30
#define MAX_BOOKINGS   200
#define NAME_LEN       30
#define PHONE_LEN      15
#define TYPE_COUNT     4
#define TAX_RATE       0.10f     /* 10% tax on the bill                 */
#define DISCOUNT_RATE  0.10f     /* 10% discount on room charges        */
#define DISCOUNT_NIGHTS 5        /* ... if guest stays 5 nights or more */
#define MAX_NIGHTS     60
#define ROOM_FILE      "rooms.txt"
#define BOOKING_FILE   "bookings.txt"

/* ---------------------------- Structures --------------------------- */
typedef struct {
    int number;                  /* room number, e.g. 101               */
    int type;                    /* index into typeNames[] / typeRates[] */
    int occupied;                /* 1 = occupied, 0 = free              */
} Room;

typedef struct {
    int   id;                    /* booking ID                          */
    char  name[NAME_LEN];        /* guest name                          */
    char  phone[PHONE_LEN];      /* guest phone number                  */
    int   room;                  /* room number                         */
    int   nights;                /* number of nights                    */
    float services;              /* food / laundry etc. (set at checkout)*/
    float total;                 /* final bill (set at checkout)        */
    int   active;                /* 1 = guest staying, 0 = checked out  */
} Booking;

/* Room types and price per night (PKR) - same index in both arrays */
const char *typeNames[TYPE_COUNT] = { "Single", "Double", "Deluxe", "Suite" };
const float typeRates[TYPE_COUNT] = { 4000.0f, 6500.0f, 9000.0f, 15000.0f };

/* ------------------------ Function prototypes ---------------------- */
/* input helpers */
static void  readText(const char *prompt, char *buf, int size);
static void  readRequired(const char *prompt, char *buf, int size);
static int   readInt(const char *prompt, int min, int max);
static float readMoney(const char *prompt, float min, float max);
static void  trim(char *s);
static int   isValidPhone(const char *phone);
static void  toLowerStr(const char *src, char *dst);
static int   containsIgnoreCase(const char *text, const char *pattern);

/* lookup helpers */
static int  findRoom(const Room rooms[], int roomCount, int number);
static int  findActiveBooking(const Booking b[], int count, int roomNo);
static int  nextBookingId(const Booking b[], int count);
static int  countFreeRooms(const Room rooms[], int roomCount);

/* billing */
static void calculateBill(int nights, float rate, float services,
                          float *roomCharges, float *discount,
                          float *tax, float *total);
static float totalRevenue(const Booking b[], int n);      /* recursion */

/* display */
static void printBookingHeader(void);
static void printBooking(const Booking *b);

/* menu operations */
static void viewRooms(const Room rooms[], int roomCount, int onlyFree);
static void checkIn(Room rooms[], int roomCount, Booking b[], int *bookCount);
static void checkOut(Room rooms[], int roomCount, Booking b[], int bookCount);
static void extendStay(Booking b[], int bookCount);
static void viewBookings(const Booking b[], int bookCount);
static void searchBooking(const Booking b[], int bookCount);
static void sortBookings(Booking b[], int bookCount);
static void showReport(const Room rooms[], int roomCount,
                       const Booking b[], int bookCount);
static void swapBookings(Booking *a, Booking *b);

/* files */
static void initRooms(Room rooms[], int *roomCount);
static void loadRooms(Room rooms[], int *roomCount);
static void saveRooms(const Room rooms[], int roomCount);
static void loadBookings(Booking b[], int *count);
static void saveBookings(const Booking b[], int count);

static void showMenu(void);


/* ====================================================================
 *  MAIN
 * ==================================================================== */
int main(void)
{
    Room    rooms[MAX_ROOMS];
    Booking bookings[MAX_BOOKINGS];
    int     roomCount = 0;
    int     bookCount = 0;
    int     choice;

    loadRooms(rooms, &roomCount);
    if (roomCount == 0)                 /* first run: create the rooms */
    {
        initRooms(rooms, &roomCount);
        saveRooms(rooms, roomCount);
    }
    loadBookings(bookings, &bookCount);

    printf("=========================================\n");
    printf("        HOTEL MANAGEMENT SYSTEM\n");
    printf("=========================================\n");
    printf("%d rooms, %d booking record(s) loaded.\n", roomCount, bookCount);

    do
    {
        showMenu();
        choice = readInt("Enter your choice (0-9): ", 0, 9);

        switch (choice)
        {
            case 1: viewRooms(rooms, roomCount, 0);                       break;
            case 2: viewRooms(rooms, roomCount, 1);                       break;
            case 3: checkIn(rooms, roomCount, bookings, &bookCount);      break;
            case 4: checkOut(rooms, roomCount, bookings, bookCount);      break;
            case 5: extendStay(bookings, bookCount);                      break;
            case 6: viewBookings(bookings, bookCount);                    break;
            case 7: searchBooking(bookings, bookCount);                   break;
            case 8: sortBookings(bookings, bookCount);                    break;
            case 9: showReport(rooms, roomCount, bookings, bookCount);    break;
            case 0: printf("\nAll data is saved. Goodbye!\n");            break;
        }
    } while (choice != 0);

    return 0;
}

static void showMenu(void)
{
    printf("\n------------- MAIN MENU -------------\n");
    printf("1. View all rooms\n");
    printf("2. View available rooms\n");
    printf("3. Check-in (book a room)\n");
    printf("4. Check-out and bill\n");
    printf("5. Extend a guest's stay\n");
    printf("6. View all bookings\n");
    printf("7. Search booking\n");
    printf("8. Sort bookings\n");
    printf("9. Summary report\n");
    printf("0. Exit\n");
    printf("-------------------------------------\n");
}


/* ====================================================================
 *  INPUT HELPERS
 * ==================================================================== */

/* Reads a line safely with fgets. '|' is replaced because it is the
 * separator in our data files. If input ends (Ctrl+D / Ctrl+Z) the
 * program exits; this is safe because every change is already saved. */
static void readText(const char *prompt, char *buf, int size)
{
    int i;
    int ch;

    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\nInput ended. Exiting program.\n");
        exit(0);
    }
    if (strchr(buf, '\n') == NULL)           /* line longer than buffer */
    {
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;                                /* throw away the extra part */
    }
    buf[strcspn(buf, "\n")] = '\0';          /* remove the newline */
    trim(buf);
    for (i = 0; buf[i] != '\0'; i++)
    {
        if (buf[i] == '|')
            buf[i] = '-';
    }
}

/* Keeps asking until the user types something */
static void readRequired(const char *prompt, char *buf, int size)
{
    do
    {
        readText(prompt, buf, size);
        if (buf[0] == '\0')
            printf("  This field cannot be empty.\n");
    } while (buf[0] == '\0');
}

/* Reads a whole number between min and max (repeats until valid) */
static int readInt(const char *prompt, int min, int max)
{
    char line[30];
    char extra;
    int  number;

    while (1)
    {
        readText(prompt, line, sizeof line);
        if (sscanf(line, "%d %c", &number, &extra) == 1 &&
            number >= min && number <= max)
            return number;
        printf("  Invalid input! Enter a number from %d to %d.\n", min, max);
    }
}

/* Reads an amount of money between min and max (repeats until valid) */
static float readMoney(const char *prompt, float min, float max)
{
    char  line[30];
    char  extra;
    float amount;

    while (1)
    {
        readText(prompt, line, sizeof line);
        if (sscanf(line, "%f %c", &amount, &extra) == 1 &&
            amount >= min && amount <= max)
            return amount;
        printf("  Invalid amount! Enter a value from %.0f to %.0f.\n", min, max);
    }
}

/* Removes spaces/tabs from the start and end of a string */
static void trim(char *s)
{
    int start = 0;
    int end = (int)strlen(s) - 1;
    int i;

    while (s[start] == ' ' || s[start] == '\t')
        start++;
    while (end >= start && (s[end] == ' ' || s[end] == '\t'))
        end--;
    for (i = 0; i <= end - start; i++)
        s[i] = s[start + i];
    s[end - start + 1] = '\0';
}

/* A phone number must have 10 to 13 characters: digits, and an
 * optional '+' as the first character (e.g. 03001234567, +923001234567) */
static int isValidPhone(const char *phone)
{
    int i;
    int len = (int)strlen(phone);

    if (len < 10 || len > 13)
        return 0;
    for (i = 0; i < len; i++)
    {
        if (i == 0 && phone[i] == '+')
            continue;
        if (!isdigit((unsigned char)phone[i]))
            return 0;
    }
    return 1;
}

/* Copies src to dst in lower case (for case-insensitive search) */
static void toLowerStr(const char *src, char *dst)
{
    int i;
    for (i = 0; src[i] != '\0'; i++)
        dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

/* 1 if 'pattern' appears anywhere inside 'text' (ignoring case) */
static int containsIgnoreCase(const char *text, const char *pattern)
{
    char t[100];
    char p[100];

    toLowerStr(text, t);
    toLowerStr(pattern, p);
    return strstr(t, p) != NULL;
}


/* ====================================================================
 *  LOOKUP HELPERS
 * ==================================================================== */

/* Position of a room number in the array, or -1 if there is no such room */
static int findRoom(const Room rooms[], int roomCount, int number)
{
    int i;
    for (i = 0; i < roomCount; i++)
    {
        if (rooms[i].number == number)
            return i;
    }
    return -1;
}

/* Position of the booking of the guest who is STILL staying in roomNo */
static int findActiveBooking(const Booking b[], int count, int roomNo)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (b[i].active == 1 && b[i].room == roomNo)
            return i;
    }
    return -1;
}

/* New booking ID = (largest ID so far) + 1 */
static int nextBookingId(const Booking b[], int count)
{
    int i;
    int max = 0;
    for (i = 0; i < count; i++)
    {
        if (b[i].id > max)
            max = b[i].id;
    }
    return max + 1;
}

static int countFreeRooms(const Room rooms[], int roomCount)
{
    int i;
    int free = 0;
    for (i = 0; i < roomCount; i++)
    {
        if (rooms[i].occupied == 0)
            free++;
    }
    return free;
}


/* ====================================================================
 *  BILLING
 * ==================================================================== */

/* Calculates the bill. Results are returned through pointers
 * (pass-by-reference), because a function can return only one value.
 *   roomCharges = nights * rate
 *   discount    = 10% of room charges if nights >= 5
 *   tax         = 10% of (room charges + services - discount)
 *   total       = room charges + services - discount + tax            */
static void calculateBill(int nights, float rate, float services,
                          float *roomCharges, float *discount,
                          float *tax, float *total)
{
    float taxable;

    *roomCharges = nights * rate;
    *discount = 0.0f;
    if (nights >= DISCOUNT_NIGHTS)
        *discount = *roomCharges * DISCOUNT_RATE;

    taxable = *roomCharges + services - *discount;
    *tax    = taxable * TAX_RATE;
    *total  = taxable + *tax;
}

/* Recursive function: adds up the bills of the first n bookings.
 * Base case     : n == 0  -> nothing left to add, return 0.
 * Recursive case: bill of the last booking + total of the others.
 * Only checked-out bookings (active == 0) have a final bill.        */
static float totalRevenue(const Booking b[], int n)
{
    if (n == 0)
        return 0.0f;
    if (b[n - 1].active == 0)
        return b[n - 1].total + totalRevenue(b, n - 1);
    return totalRevenue(b, n - 1);
}


/* ====================================================================
 *  DISPLAY HELPERS
 * ==================================================================== */

static void printBookingHeader(void)
{
    printf("\n%-5s %-22s %-14s %-6s %-7s %-12s %s\n",
           "ID", "Guest", "Phone", "Room", "Nights", "Status", "Bill (PKR)");
    printf("-------------------------------------------------------------------------------\n");
}

/* Pointer to struct: members are reached with the -> operator */
static void printBooking(const Booking *b)
{
    printf("%-5d %-22.22s %-14s %-6d %-7d %-12s ",
           b->id, b->name, b->phone, b->room, b->nights,
           b->active ? "Staying" : "Checked out");
    if (b->active)
        printf("-\n");
    else
        printf("%.2f\n", b->total);
}


/* ====================================================================
 *  1 & 2. VIEW ROOMS  (onlyFree = 1 shows only free rooms)
 * ==================================================================== */
static void viewRooms(const Room rooms[], int roomCount, int onlyFree)
{
    int i;
    int shown = 0;

    printf("\n%s\n", onlyFree ? "--- Available Rooms ---" : "--- All Rooms ---");
    printf("%-8s %-10s %-14s %s\n", "Room", "Type", "Rate/night", "Status");
    printf("--------------------------------------------\n");

    for (i = 0; i < roomCount; i++)
    {
        if (onlyFree && rooms[i].occupied)
            continue;                       /* skip occupied rooms */
        printf("%-8d %-10s %-14.0f %s\n",
               rooms[i].number, typeNames[rooms[i].type],
               typeRates[rooms[i].type],
               rooms[i].occupied ? "Occupied" : "Free");
        shown++;
    }
    if (shown == 0)
        printf("No rooms to show.\n");
}


/* ====================================================================
 *  3. CHECK-IN
 * ==================================================================== */
static void checkIn(Room rooms[], int roomCount, Booking b[], int *bookCount)
{
    Booking nb;
    int roomNo, idx;

    if (*bookCount >= MAX_BOOKINGS)
    {
        printf("\nBooking records are full (%d).\n", MAX_BOOKINGS);
        return;
    }
    if (countFreeRooms(rooms, roomCount) == 0)
    {
        printf("\nSorry, all rooms are occupied.\n");
        return;
    }

    printf("\n--- Check-in ---\n");
    viewRooms(rooms, roomCount, 1);
    printf("\n");

    readRequired("Guest name   : ", nb.name, NAME_LEN);

    while (1)
    {
        readRequired("Phone number : ", nb.phone, PHONE_LEN);
        if (isValidPhone(nb.phone))
            break;
        printf("  Invalid phone! Use 10-13 digits (optional + at the start).\n");
    }

    while (1)
    {
        roomNo = readInt("Room number (0 = cancel): ", 0, 9999);
        if (roomNo == 0)
        {
            printf("Check-in cancelled.\n");
            return;
        }
        idx = findRoom(rooms, roomCount, roomNo);
        if (idx == -1)
            printf("  There is no room %d.\n", roomNo);
        else if (rooms[idx].occupied)
            printf("  Room %d is already occupied.\n", roomNo);
        else
            break;
    }

    nb.nights = readInt("Number of nights (1-60): ", 1, MAX_NIGHTS);
    nb.id       = nextBookingId(b, *bookCount);
    nb.room     = roomNo;
    nb.services = 0.0f;
    nb.total    = 0.0f;
    nb.active   = 1;

    b[*bookCount] = nb;
    (*bookCount)++;
    rooms[idx].occupied = 1;

    saveRooms(rooms, roomCount);
    saveBookings(b, *bookCount);

    printf("\nCheck-in successful! Booking ID: %d | %s -> Room %d (%s) for %d night(s)\n",
           nb.id, nb.name, roomNo, typeNames[rooms[idx].type], nb.nights);
    printf("Estimated room charges: %.2f PKR (before tax)\n",
           nb.nights * typeRates[rooms[idx].type]);
}


/* ====================================================================
 *  4. CHECK-OUT AND BILL
 * ==================================================================== */
static void checkOut(Room rooms[], int roomCount, Booking b[], int bookCount)
{
    int   roomNo, ridx, bidx;
    float rate, services;
    float roomCharges, discount, tax, total;

    printf("\n--- Check-out ---\n");
    roomNo = readInt("Room number (0 = cancel): ", 0, 9999);
    if (roomNo == 0)
        return;

    ridx = findRoom(rooms, roomCount, roomNo);
    bidx = findActiveBooking(b, bookCount, roomNo);
    if (ridx == -1 || bidx == -1)
    {
        printf("No guest is staying in room %d.\n", roomNo);
        return;
    }

    rate     = typeRates[rooms[ridx].type];
    services = readMoney("Extra services (food, laundry...) in PKR [0 if none]: ",
                         0.0f, 1000000.0f);

    calculateBill(b[bidx].nights, rate, services,
                  &roomCharges, &discount, &tax, &total);

    printf("\n=========== HOTEL BILL ===========\n");
    printf("Booking ID : %d\n", b[bidx].id);
    printf("Guest      : %s\n", b[bidx].name);
    printf("Room       : %d (%s)\n", roomNo, typeNames[rooms[ridx].type]);
    printf("----------------------------------\n");
    printf("Room charges (%d x %.0f) : %10.2f\n", b[bidx].nights, rate, roomCharges);
    printf("Extra services          : %10.2f\n", services);
    printf("Discount                : %10.2f\n", -discount);
    printf("Tax (%.0f%%)              : %10.2f\n", TAX_RATE * 100, tax);
    printf("----------------------------------\n");
    printf("TOTAL TO PAY (PKR)      : %10.2f\n", total);
    printf("==================================\n");

    b[bidx].services = services;
    b[bidx].total    = total;
    b[bidx].active   = 0;
    rooms[ridx].occupied = 0;

    saveRooms(rooms, roomCount);
    saveBookings(b, bookCount);
    printf("Check-out complete. Room %d is free again.\n", roomNo);
}


/* ====================================================================
 *  5. EXTEND A STAY
 * ==================================================================== */
static void extendStay(Booking b[], int bookCount)
{
    int roomNo, idx, extra;

    printf("\n--- Extend Stay ---\n");
    roomNo = readInt("Room number (0 = cancel): ", 0, 9999);
    if (roomNo == 0)
        return;

    idx = findActiveBooking(b, bookCount, roomNo);
    if (idx == -1)
    {
        printf("No guest is staying in room %d.\n", roomNo);
        return;
    }

    printf("%s is staying %d night(s).\n", b[idx].name, b[idx].nights);
    if (b[idx].nights >= MAX_NIGHTS)
    {
        printf("Maximum stay of %d nights already reached.\n", MAX_NIGHTS);
        return;
    }
    extra = readInt("Extra nights to add: ", 1, MAX_NIGHTS - b[idx].nights);
    b[idx].nights += extra;
    saveBookings(b, bookCount);
    printf("Stay extended. New total: %d night(s).\n", b[idx].nights);
}


/* ====================================================================
 *  6. VIEW ALL BOOKINGS
 * ==================================================================== */
static void viewBookings(const Booking b[], int bookCount)
{
    int i;

    if (bookCount == 0)
    {
        printf("\nNo bookings yet.\n");
        return;
    }
    printf("\n--- All Bookings ---");
    printBookingHeader();
    for (i = 0; i < bookCount; i++)
        printBooking(&b[i]);
    printf("\nTotal records: %d\n", bookCount);
}


/* ====================================================================
 *  7. SEARCH BOOKING
 * ==================================================================== */
static void searchBooking(const Booking b[], int bookCount)
{
    int  i, choice, number;
    int  found = 0;
    char key[40];

    printf("\n--- Search Booking ---\n");
    printf("1. By booking ID\n2. By room number\n3. By guest name (partial)\n4. By phone (partial)\n");
    choice = readInt("Choose option (1-4): ", 1, 4);

    if (choice <= 2)
        number = readInt("Enter number: ", 1, 9999);
    else
        readRequired("Enter search text: ", key, sizeof key);

    for (i = 0; i < bookCount; i++)
    {
        int match = 0;
        switch (choice)
        {
            case 1: match = (b[i].id == number);                    break;
            case 2: match = (b[i].room == number);                  break;
            case 3: match = containsIgnoreCase(b[i].name, key);     break;
            case 4: match = (strstr(b[i].phone, key) != NULL);      break;
        }
        if (match)
        {
            if (!found)
                printBookingHeader();
            printBooking(&b[i]);
            found++;
        }
    }
    if (found == 0)
        printf("No matching booking found.\n");
    else
        printf("\n%d record(s) found.\n", found);
}


/* ====================================================================
 *  8. SORT BOOKINGS (bubble sort)
 * ==================================================================== */

/* Pass-by-reference: swaps the contents of two bookings */
static void swapBookings(Booking *a, Booking *b)
{
    Booking temp = *a;
    *a = *b;
    *b = temp;
}

static void sortBookings(Booking b[], int bookCount)
{
    int  i, j, choice, swap;
    char x[NAME_LEN], y[NAME_LEN];

    if (bookCount < 2)
    {
        printf("\nNeed at least 2 bookings to sort.\n");
        return;
    }
    printf("\n--- Sort Bookings ---\n");
    printf("1. By guest name (A-Z)\n2. By nights (high to low)\n3. By bill (high to low)\n4. By booking ID\n");
    choice = readInt("Choose option (1-4): ", 1, 4);

    for (i = 0; i < bookCount - 1; i++)
    {
        for (j = 0; j < bookCount - 1 - i; j++)
        {
            swap = 0;
            switch (choice)
            {
                case 1:
                    toLowerStr(b[j].name, x);
                    toLowerStr(b[j + 1].name, y);
                    swap = strcmp(x, y) > 0;
                    break;
                case 2: swap = b[j].nights < b[j + 1].nights; break;
                case 3: swap = b[j].total  < b[j + 1].total;  break;
                case 4: swap = b[j].id     > b[j + 1].id;     break;
            }
            if (swap)
                swapBookings(&b[j], &b[j + 1]);
        }
    }
    saveBookings(b, bookCount);
    printf("Sorted successfully.\n");
    viewBookings(b, bookCount);
}


/* ====================================================================
 *  9. SUMMARY REPORT
 * ==================================================================== */
static void showReport(const Room rooms[], int roomCount,
                       const Booking b[], int bookCount)
{
    int stats[TYPE_COUNT][2] = {{0}};   /* [room type][0 = free, 1 = occupied] */
    int i, t;
    int occupied = 0;
    int staying  = 0;

    for (i = 0; i < roomCount; i++)
    {
        stats[rooms[i].type][rooms[i].occupied]++;
        if (rooms[i].occupied)
            occupied++;
    }
    for (i = 0; i < bookCount; i++)
    {
        if (b[i].active)
            staying++;
    }

    printf("\n=========== HOTEL SUMMARY ===========\n");
    printf("%-10s %-12s %-6s %-9s %s\n", "Type", "Rate/night", "Free", "Occupied", "Total");
    printf("---------------------------------------------\n");
    for (t = 0; t < TYPE_COUNT; t++)
    {
        printf("%-10s %-12.0f %-6d %-9d %d\n", typeNames[t], typeRates[t],
               stats[t][0], stats[t][1], stats[t][0] + stats[t][1]);
    }
    printf("---------------------------------------------\n");
    printf("Total rooms        : %d\n", roomCount);
    printf("Occupied rooms     : %d (%.1f%% occupancy)\n", occupied,
           roomCount > 0 ? occupied * 100.0 / roomCount : 0.0);
    printf("Guests staying now : %d\n", staying);
    printf("Total bookings     : %d\n", bookCount);
    printf("Revenue (checked-out guests): %.2f PKR\n", totalRevenue(b, bookCount));
    printf("=====================================\n");
}


/* ====================================================================
 *  FILE HANDLING
 *  rooms.txt    : number|type|occupied
 *  bookings.txt : id|name|phone|room|nights|services|total|active
 * ==================================================================== */

/* Creates the default rooms the first time the program runs */
static void initRooms(Room rooms[], int *roomCount)
{
    /* 2D array: each row = {first room number, how many rooms, type} */
    int plan[TYPE_COUNT][3] = {
        { 101, 5, 0 },    /* 5 Single rooms : 101-105 */
        { 201, 5, 1 },    /* 5 Double rooms : 201-205 */
        { 301, 3, 2 },    /* 3 Deluxe rooms : 301-303 */
        { 401, 2, 3 }     /* 2 Suites       : 401-402 */
    };
    int t, k;

    *roomCount = 0;
    for (t = 0; t < TYPE_COUNT; t++)
    {
        for (k = 0; k < plan[t][1]; k++)
        {
            rooms[*roomCount].number   = plan[t][0] + k;
            rooms[*roomCount].type     = plan[t][2];
            rooms[*roomCount].occupied = 0;
            (*roomCount)++;
        }
    }
}

static void loadRooms(Room rooms[], int *roomCount)
{
    FILE *fp = fopen(ROOM_FILE, "r");
    Room  r;

    *roomCount = 0;
    if (fp == NULL)
        return;

    while (*roomCount < MAX_ROOMS &&
           fscanf(fp, "%d|%d|%d", &r.number, &r.type, &r.occupied) == 3)
    {
        if (r.type >= 0 && r.type < TYPE_COUNT)
        {
            rooms[*roomCount] = r;
            (*roomCount)++;
        }
    }
    fclose(fp);
}

static void saveRooms(const Room rooms[], int roomCount)
{
    FILE *fp = fopen(ROOM_FILE, "w");
    int   i;

    if (fp == NULL)
    {
        printf("WARNING: could not save %s\n", ROOM_FILE);
        return;
    }
    for (i = 0; i < roomCount; i++)
        fprintf(fp, "%d|%d|%d\n", rooms[i].number, rooms[i].type, rooms[i].occupied);
    fclose(fp);
}

static void loadBookings(Booking b[], int *count)
{
    FILE   *fp = fopen(BOOKING_FILE, "r");
    char    line[200];
    Booking t;

    *count = 0;
    if (fp == NULL)
        return;

    while (*count < MAX_BOOKINGS && fgets(line, sizeof line, fp) != NULL)
    {
        if (sscanf(line, "%d|%29[^|]|%14[^|]|%d|%d|%f|%f|%d",
                   &t.id, t.name, t.phone, &t.room, &t.nights,
                   &t.services, &t.total, &t.active) == 8)
        {
            b[*count] = t;
            (*count)++;
        }
    }
    fclose(fp);
}

static void saveBookings(const Booking b[], int count)
{
    FILE *fp = fopen(BOOKING_FILE, "w");
    int   i;

    if (fp == NULL)
    {
        printf("WARNING: could not save %s\n", BOOKING_FILE);
        return;
    }
    for (i = 0; i < count; i++)
    {
        fprintf(fp, "%d|%s|%s|%d|%d|%.2f|%.2f|%d\n",
                b[i].id, b[i].name, b[i].phone, b[i].room,
                b[i].nights, b[i].services, b[i].total, b[i].active);
    }
    fclose(fp);
}

