/* fileio.c：讀寫檔案 (IMPORT、SAVE、LOAD) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"
#include "fileio.h"

/* 把 fgets 讀到的結尾換行拿掉 */
void chomp(char *line)
{
    int n = strlen(line);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
        line[n - 1] = '\0';
        n--;
    }
}

/* 解析一行 stock：<pid>###<name>@@@<qty>&&&<cost>，成功回傳 1 */
static int parse_stock_line(const char *line, char *pid, char *name, int *qty, int *cost)
{
    const char *p1 = strstr(line, "###");
    const char *p2 = strstr(line, "@@@");
    const char *p3 = strstr(line, "&&&");
    int len;

    if (p1 == NULL || p2 == NULL || p3 == NULL)
        return 0;

    len = p1 - line;
    strncpy(pid, line, len);
    pid[len] = '\0';

    len = p2 - (p1 + 3);
    strncpy(name, p1 + 3, len);     /* 名字保留所有空白 */
    name[len] = '\0';

    *qty = atoi(p2 + 3);
    *cost = atoi(p3 + 3);
    return 1;
}

void cmd_import(const char *file)
{
    FILE *fp = fopen(file, "r");
    char line[LINE_LEN];
    char pid[LINE_LEN], name[LINE_LEN];
    int qty, cost;
    int count = 0;

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }
    while (fgets(line, sizeof line, fp) != NULL) {
        chomp(line);
        if (line[0] == '\0')
            continue;
        if (!parse_stock_line(line, pid, name, &qty, &cost))
            continue;
        Product *p = get_or_create_product(pid, name);
        add_batch(p, next_batch_id, qty, cost);
        next_batch_id++;
        count++;
    }
    fclose(fp);
    printf("OK IMPORT %d\n", count);
}

void cmd_save(const char *file)
{
    FILE *fp = fopen(file, "w");
    Product *p;
    Batch *b;
    int product_count = 0, batch_count = 0;

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }
    for (p = products; p != NULL; p = p->next) {
        product_count++;
        for (b = p->head; b != NULL; b = b->next)
            if (b->qty > 0)
                batch_count++;
    }

    fprintf(fp, "NEXT_BATCH %d\n", next_batch_id);
    fprintf(fp, "PRODUCTS %d\n", product_count);
    for (p = products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n", p->name);
    }
    if (promo_on) {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n", promo_a, promo_n, promo_b, promo_p);
    } else {
        fprintf(fp, "PROMO 0\n");
    }
    fprintf(fp, "TOTALS %d %d %d\n", revenue, cogs, gift_cost);
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (p = products; p != NULL; p = p->next)
        for (b = p->head; b != NULL; b = b->next)
            if (b->qty > 0)
                fprintf(fp, "%s %d %d %d\n", p->id, b->id, b->qty, b->unit_cost);
    fclose(fp);
    printf("OK SAVE\n");
}

void cmd_load(const char *file)
{
    FILE *fp = fopen(file, "r");
    char line[LINE_LEN];
    char pid[LINE_LEN], a[LINE_LEN], b[LINE_LEN];
    int i, n, x, y, z;
    Product *p;

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }
    clear_store();      /* 檔案打得開才清掉舊資料，購物車也一起關閉 */

    fgets(line, sizeof line, fp);
    sscanf(line, "NEXT_BATCH %d", &next_batch_id);

    fgets(line, sizeof line, fp);
    sscanf(line, "PRODUCTS %d", &n);
    for (i = 0; i < n; i++) {
        fgets(line, sizeof line, fp);
        sscanf(line, "%255s %d", pid, &x);
        fgets(line, sizeof line, fp);
        chomp(line);                        /* 這一行是名字 */
        p = get_or_create_product(pid, line);
        p->price = x;
    }

    fgets(line, sizeof line, fp);
    sscanf(line, "PROMO %d", &n);
    if (n == 1) {
        fgets(line, sizeof line, fp);
        sscanf(line, "%255s %d %255s %d", a, &x, b, &y);
        promo_on = 1;
        strcpy(promo_a, a);
        promo_n = x;
        strcpy(promo_b, b);
        promo_p = y;
    }

    fgets(line, sizeof line, fp);
    sscanf(line, "TOTALS %d %d %d", &revenue, &cogs, &gift_cost);

    fgets(line, sizeof line, fp);
    sscanf(line, "BATCHES %d", &n);
    for (i = 0; i < n; i++) {
        fgets(line, sizeof line, fp);
        sscanf(line, "%255s %d %d %d", pid, &x, &y, &z);
        p = find_product(pid);
        add_batch(p, x, y, z);
    }
    fclose(fp);
    printf("OK LOAD\n");
}
