/* main.c：讀一行指令，拆開參數，再呼叫別的檔案裡的函式 */
#include <stdio.h>
#include <string.h>
#include "store.h"
#include "fileio.h"

/* 處理一行指令，遇到 QUIT 回傳 1，其他回傳 0 */
static int run_command(const char *line)
{
    char cmd[LINE_LEN];
    char a[LINE_LEN], b[LINE_LEN], c[LINE_LEN];
    int x, y;

    if (sscanf(line, "%255s", cmd) != 1)
        return 0;                       /* 空行，跳過 */

    if (strcmp(cmd, "IMPORT") == 0) {
        sscanf(line, "%*s %255s", a);
        cmd_import(a);
    } else if (strcmp(cmd, "PRICE") == 0) {
        sscanf(line, "%*s %255s %d", a, &x);
        cmd_price(a, x);
    } else if (strcmp(cmd, "PROMO") == 0) {
        sscanf(line, "%*s %255s %d %255s %d", a, &x, b, &y);
        cmd_promo(a, x, b, y);
    } else if (strcmp(cmd, "CART") == 0) {
        sscanf(line, "%*s %255s", a);
        cmd_cart(a);
    } else if (strcmp(cmd, "ADD") == 0) {
        sscanf(line, "%*s %255s %255s %d", a, c, &x);
        cmd_add(a, c, x);
    } else if (strcmp(cmd, "CHECKOUT") == 0) {
        sscanf(line, "%*s %255s", a);
        cmd_checkout(a);
    } else if (strcmp(cmd, "QUERY") == 0) {
        sscanf(line, "%*s %255s", a);
        cmd_query(a);
    } else if (strcmp(cmd, "REPORT") == 0) {
        cmd_report();
    } else if (strcmp(cmd, "SAVE") == 0) {
        sscanf(line, "%*s %255s", a);
        cmd_save(a);
    } else if (strcmp(cmd, "LOAD") == 0) {
        sscanf(line, "%*s %255s", a);
        cmd_load(a);
    } else if (strcmp(cmd, "QUIT") == 0) {
        printf("BYE\n");
        return 1;
    }
    return 0;
}

int main(void)
{
    char line[LINE_LEN];

    init_store();
    while (fgets(line, sizeof line, stdin) != NULL) {
        chomp(line);
        if (run_command(line))
            break;
    }
    clear_store();
    return 0;
}
