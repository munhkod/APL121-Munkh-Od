/*
 * APL121 - Бие даалт №2 (Мини төсөл)
 * Сэдэв №4: Цахилгааны төлбөр -> Байрны тоолуурын бүртгэл
 *
 * Компайл:    gcc main.c -o main
 * Ажиллуулах: ./main   (bd2 хавтас дотроос)
 */
#include <stdio.h>
#include <string.h>

/* ---- Тариф: №1-ийн дүрэм хэвээр (төгрөг, кВт.ц) ---- */
#define TIER1_LIMIT   150
#define TIER2_LIMIT   300
#define TIER1_PRICE   150
#define TIER2_PRICE   200
#define TIER3_PRICE   280
#define SERVICE_FEE   2000
#define ELDER_LIMIT   200    /* ахмадын хөнгөлөлт эдлэх хэрэглээ */

/* ---- Хязгаар ---- */
#define MAX_HOMES     100
#define NAME_SIZE     31     /* 30 үсэг + төгсгөлийн тэмдэг */
#define MONTHS        12
#define MAX_UNIT      9999
#define MAX_READING   999999
#define MAX_MONTH_KWH 5000
#define DATA_FILE     "data/households.txt"
#define TEMP_FILE     "data/households.tmp"

typedef struct {
    int unit;                  /* тоот                                */
    char owner[NAME_SIZE];     /* эзэмшигч                            */
    int elder;                 /* ахмад настантай эсэх (1/0)          */
    int months;                /* хэдэн сарын заалт орсон (0-12)      */
    int reading[MONTHS + 1];   /* [0] - эхний заалт, [1..12] - сарынх */
    int paid;                  /* нийт төлсөн дүн                     */
} Home;

/* Оролт */
int readLine(char text[], int size);
int readInt(const char prompt[], int min, int max, int *value);
/* Тооцоо */
int calcBill(int kwh, int elder);
int monthKwh(const Home *h, int month);
int totalBill(const Home *h, int month);
int debt(const Home *h);
/* Хайлт, эрэмбэлэлт */
int findHome(const Home homes[], int count, int unit);
void swapHomes(Home *a, Home *b);
void sortByDebt(Home homes[], int count);
/* Цэсийн үйлдлүүд */
void showMenu(void);
void addHome(Home homes[], int *count);
void listHomes(const Home homes[], int count);
void showHome(const Home *h);
int askHome(const Home homes[], int count);
void addReading(Home *h);
void payBill(Home *h);
void showDebtors(Home homes[], int count);
/* Файл */
int validHome(const Home *h);
int loadHomes(Home homes[], int *count);
int saveHomes(const Home homes[], int count);

int main(void)
{
    Home homes[MAX_HOMES];
    int count, choice, i, inputOpen;

    if (!loadHomes(homes, &count)) {
        printf("Aldaa! %s failiig unshij chadsangui. Failaa shalgana uu.\n", DATA_FILE);
        return 1;              /* уншиж чадаагүй файлыг дарж бичихгүй */
    }
    printf("=== BAIRNII TOOLUURIIN BURTGEL ===\n%d ail achaallaa.\n", count);

    do {
        showMenu();
        inputOpen = readInt("Songolt: ", 0, 7, &choice);
        if (!inputOpen) choice = 0;     /* Ctrl+Z: хадгалаад гарна */

        switch (choice) {
        case 1: addHome(homes, &count); break;
        case 2: listHomes(homes, count); break;
        case 3: i = askHome(homes, count); if (i >= 0) showHome(&homes[i]); break;
        case 4: i = askHome(homes, count); if (i >= 0) addReading(&homes[i]); break;
        case 5: i = askHome(homes, count); if (i >= 0) payBill(&homes[i]); break;
        case 6: showDebtors(homes, count); break;
        default:                        /* 7 - хадгалах, 0 - хадгалаад гарах */
            if (saveHomes(homes, count)) {
                printf("%d ail hadgallaa.\n", count);
            } else {
                printf("Aldaa! Hadgalj chadsangui. data havtsaa shalgana uu.\n");
                if (inputOpen) choice = 7;   /* өгөгдөл алдахгүйн тулд гарахгүй */
            }
        }
    } while (choice != 0);
    return 0;
}

/* ================= Оролт ================= */

/* Нэг мөр уншина. Оролт дууссан бол 0 буцаана. Хэт урт мөрийг хоосон болгоно. */
int readLine(char text[], int size)
{
    int c;

    if (fgets(text, size, stdin) == NULL) return 0;
    if (strchr(text, '\n') == NULL && (int)strlen(text) == size - 1) {
        c = getchar();
        if (c != '\n' && c != EOF) {
            while (c != '\n' && c != EOF) c = getchar();   /* үлдэгдлийг хаяна */
            text[0] = '\0';
        }
    }
    text[strcspn(text, "\n")] = '\0';
    return 1;
}

/* min-max хоорондох бүхэл тоо орох хүртэл асууна. Оролт дууссан бол 0. */
int readInt(const char prompt[], int min, int max, int *value)
{
    char text[32], extra;

    while (1) {
        printf("%s", prompt);
        if (!readLine(text, sizeof text)) return 0;
        /* "12abc" гэвэл extra-д 'a' орж, sscanf 2 буцаана */
        if (strlen(text) <= 9 && sscanf(text, "%d %c", value, &extra) == 1
            && *value >= min && *value <= max) return 1;
        printf("Aldaa! %d-%d hoorond buhel too oruulna uu.\n", min, max);
    }
}

/* ================= Тооцоо ================= */

/* №1-ээс: нэг сарын хэрэглээ -> төлөх дүн */
int calcBill(int kwh, int elder)
{
    int bill;

    if (kwh <= TIER1_LIMIT) {
        bill = kwh * TIER1_PRICE;
    } else if (kwh <= TIER2_LIMIT) {
        bill = TIER1_LIMIT * TIER1_PRICE + (kwh - TIER1_LIMIT) * TIER2_PRICE;
    } else {
        bill = TIER1_LIMIT * TIER1_PRICE
             + (TIER2_LIMIT - TIER1_LIMIT) * TIER2_PRICE
             + (kwh - TIER2_LIMIT) * TIER3_PRICE;
    }
    bill = bill + SERVICE_FEE;

    if (elder == 1 && kwh <= ELDER_LIMIT) {
        bill = bill * 90 / 100;         /* 10% хөнгөлөлт */
    }
    return bill;
}

/* Сарын хэрэглээ = энэ сарын заалт - өмнөх сарын заалт */
int monthKwh(const Home *h, int month)
{
    return h->reading[month] - h->reading[month - 1];
}

/* РЕКУРС: 1-ээс month хүртэлх саруудын төлбөрийн нийлбэр */
int totalBill(const Home *h, int month)
{
    if (month == 0) return 0;           /* зогсох нөхцөл */
    return totalBill(h, month - 1) + calcBill(monthKwh(h, month), h->elder);
}

int debt(const Home *h)
{
    return totalBill(h, h->months) - h->paid;
}

/* ================= Хайлт, эрэмбэлэлт ================= */

/* Тоотоор дараалан хайна: индекс, олдохгүй бол -1 */
int findHome(const Home homes[], int count, int unit)
{
    int i;

    for (i = 0; i < count; i++) {
        if (homes[i].unit == unit) return i;
    }
    return -1;
}

/* ЗААГЧ: хоёр айлын байрыг солино */
void swapHomes(Home *a, Home *b)
{
    Home temp = *a;
    *a = *b;
    *b = temp;
}

/* Bubble sort: өр ихээс бага руу, тэнцвэл нэрийн үсгээр */
void sortByDebt(Home homes[], int count)
{
    int i, j, left, right;

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1 - i; j++) {
            left = debt(&homes[j]);
            right = debt(&homes[j + 1]);
            if (left < right || (left == right
                && strcmp(homes[j].owner, homes[j + 1].owner) > 0)) {
                swapHomes(&homes[j], &homes[j + 1]);
            }
        }
    }
}

/* ================= Цэсийн үйлдлүүд ================= */

void showMenu(void)
{
    printf("\n1. Ail nemeh\n2. Buh ail\n3. Tootoor haih\n4. Sariin zaalt oruulah\n"
           "5. Tulbur tuluh\n6. Urtei ailuud (eremblene)\n7. Hadgalah\n0. Garah\n");
}

void addHome(Home homes[], int *count)
{
    Home h = {0};
    char name[NAME_SIZE];

    if (*count == MAX_HOMES) {
        printf("Burtgel duursen (%d ail).\n", MAX_HOMES);
        return;
    }
    if (!readInt("Toot: ", 1, MAX_UNIT, &h.unit)) return;
    if (findHome(homes, *count, h.unit) >= 0) {
        printf("Ene toot burtgeltei baina.\n");
        return;
    }
    do {
        printf("Ezemshigch (1-%d useg): ", NAME_SIZE - 1);
        if (!readLine(name, sizeof name)) return;
        /* Эхний зайг алгасна; зөвхөн зай бичвэл owner хоосон үлдэнэ */
        sscanf(name, " %30[^\n]", h.owner);
    } while (strlen(h.owner) == 0);
    if (!readInt("Ahmad nastan baigaa yu? (1 - tiim, 0 - ugui): ", 0, 1, &h.elder)) return;
    if (!readInt("Tooluuriin ehnii zaalt: ", 0, MAX_READING, &h.reading[0])) return;

    homes[*count] = h;
    (*count)++;
    printf("Ail nemegdlee.\n");
}

void listHomes(const Home homes[], int count)
{
    int i;

    printf("\n%-6s %-30s %4s %12s %12s\n", "Toot", "Ezemshigch", "Sar", "Tulsun", "Ur");
    for (i = 0; i < count; i++) {
        printf("%-6d %-30s %4d %12d %12d\n", homes[i].unit, homes[i].owner,
               homes[i].months, homes[i].paid, debt(&homes[i]));
    }
    if (count == 0) printf("Ail alga.\n");
}

/* Нэг айлын сар бүрийн төлбөрийн хуудас */
void showHome(const Home *h)
{
    int m, kwh;

    printf("\nToot %d, %s%s\n", h->unit, h->owner, h->elder ? " (ahmad nastantai)" : "");
    printf("%-6s %8s %8s %12s\n", "Sar", "Zaalt", "kVt.ts", "Tulbur(tug)");
    printf("%-6s %8d\n", "Ehnii", h->reading[0]);
    for (m = 1; m <= h->months; m++) {
        kwh = monthKwh(h, m);
        printf("%-6d %8d %8d %12d\n", m, h->reading[m], kwh, calcBill(kwh, h->elder));
    }
    printf("Niit: %d, tulsun: %d, ur: %d tug\n",
           totalBill(h, h->months), h->paid, debt(h));
}

/* Тоот асууж айлын индексийг олно, олдохгүй бол -1 */
int askHome(const Home homes[], int count)
{
    int unit, i;

    if (!readInt("Toot: ", 1, MAX_UNIT, &unit)) return -1;
    i = findHome(homes, count, unit);
    if (i < 0) printf("%d toot oldsongui.\n", unit);
    return i;
}

/* ЗААГЧ: айлын шинэ сарын заалтыг нэмнэ */
void addReading(Home *h)
{
    int last = h->reading[h->months], max = last + MAX_MONTH_KWH, value;

    /* shortcut: нэг жилийн 12 сар л хадгална, олон жил хэрэгтэй бол массивыг томсгоно */
    if (h->months == MONTHS) {
        printf("12 sariin zaalt buren orson.\n");
        return;
    }
    if (max > MAX_READING) max = MAX_READING;
    printf("%d-r sar, umnuh zaalt: %d\n", h->months + 1, last);
    if (!readInt("Shine zaalt: ", last, max, &value)) return;

    h->months++;
    h->reading[h->months] = value;
    printf("Hereglee %d kVt.ts, tulbur %d tug.\n", monthKwh(h, h->months),
           calcBill(monthKwh(h, h->months), h->elder));
}

/* ЗААГЧ: айлын төлсөн дүнг нэмнэ (өрөөс илүү төлүүлэхгүй) */
void payBill(Home *h)
{
    int owed = debt(h), amount;

    if (owed == 0) {
        printf("Urgui ail baina.\n");
        return;
    }
    printf("Ur: %d tug\n", owed);
    if (!readInt("Tuluh dun: ", 1, owed, &amount)) return;
    h->paid += amount;
    printf("Tulugdluu. Uldsen ur: %d tug\n", debt(h));
}

void showDebtors(Home homes[], int count)
{
    int i;

    sortByDebt(homes, count);
    printf("\n%-6s %-30s %12s\n", "Toot", "Ezemshigch", "Ur(tug)");
    for (i = 0; i < count && debt(&homes[i]) > 0; i++) {
        printf("%-6d %-30s %12d\n", homes[i].unit, homes[i].owner, debt(&homes[i]));
    }
    if (i == 0) printf("Urtei ail alga.\n");
}

/* ================= Файл ================= */
/* Мөр бүр: тоот ахмад сарын_тоо төлсөн заалт0 заалт1 ... эзэмшигч */

/* Файлаас уншсан эхний 4 тоо зөв эсэх */
int validHome(const Home *h)
{
    return h->unit >= 1 && h->unit <= MAX_UNIT && (h->elder == 0 || h->elder == 1)
        && h->months >= 0 && h->months <= MONTHS && h->paid >= 0;
}

/* Файлгүй бол хоосон эхэлнэ. Файл эвдэрсэн бол 0 буцаана. */
int loadHomes(Home homes[], int *count)
{
    FILE *f = fopen(DATA_FILE, "r");
    int ok = 1, m, got;

    *count = 0;
    if (f == NULL) return 1;

    while (ok) {
        Home h = {0};

        got = fscanf(f, "%d %d %d %d", &h.unit, &h.elder, &h.months, &h.paid);
        if (got == EOF) break;
        ok = got == 4 && validHome(&h) && *count < MAX_HOMES
             && findHome(homes, *count, h.unit) < 0;
        for (m = 0; ok && m <= h.months; m++) {
            ok = fscanf(f, "%d", &h.reading[m]) == 1
                 && h.reading[m] >= 0 && h.reading[m] <= MAX_READING;
            if (ok && m > 0) {
                ok = monthKwh(&h, m) >= 0 && monthKwh(&h, m) <= MAX_MONTH_KWH;
            }
        }
        ok = ok && fscanf(f, " %30[^\n]", h.owner) == 1 && debt(&h) >= 0;
        if (ok) homes[(*count)++] = h;
    }
    fclose(f);
    return ok;
}

/* Түр файлд бүтэн бичсэний дараа л хуучныг солино */
int saveHomes(const Home homes[], int count)
{
    FILE *f = fopen(TEMP_FILE, "w");
    int i, m, failed;

    if (f == NULL) return 0;
    for (i = 0; i < count; i++) {
        fprintf(f, "%d %d %d %d", homes[i].unit, homes[i].elder,
                homes[i].months, homes[i].paid);
        for (m = 0; m <= homes[i].months; m++) {
            fprintf(f, " %d", homes[i].reading[m]);
        }
        fprintf(f, " %s\n", homes[i].owner);
    }
    failed = ferror(f);
    if (fclose(f) != 0 || failed) return 0;
    remove(DATA_FILE);
    return rename(TEMP_FILE, DATA_FILE) == 0;
}
