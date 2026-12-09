#ifndef STORE_H
#define STORE_H

#define ID_LEN 16      /* 15 個字元 + '\0' */
#define NAME_LEN 32    /* 31 個字元 + '\0' */
#define LINE_LEN 256   /* 一行最多 128 字元，開大一點比較安全 */
#define NO_PRICE (-1)  /* 還沒定價 */

/* 一個進貨批次 */
typedef struct Batch {
    int id;
    int qty;
    int unit_cost;
    struct Batch *next;
} Batch;

/* 一個商品，批次串列的第一個 (head) 是最舊的 */
typedef struct Product {
    char id[ID_LEN];
    char name[NAME_LEN];
    int price;
    Batch *head;
    struct Product *next;
} Product;

/* 購物車裡的一項 */
typedef struct CartItem {
    char pid[ID_LEN];
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart {
    char id[ID_LEN];
    CartItem *items;
    struct Cart *next;
} Cart;

/* 全域變數 (定義在 store.c) */
extern Product *products;
extern Cart *carts;
extern int promo_on;
extern char promo_a[ID_LEN];
extern int promo_n;
extern char promo_b[ID_LEN];
extern int promo_p;
extern int next_batch_id;
extern int revenue, cogs, gift_cost;

/* 初始化與釋放 */
void init_store(void);
void clear_store(void);

/* 商品與批次 */
Product *find_product(const char *pid);
Product *get_or_create_product(const char *pid, const char *name);
void add_batch(Product *p, int id, int qty, int unit_cost);
int product_stock(const Product *p);
int take_fifo(Product *p, int qty);

/* 指令 */
void cmd_price(const char *pid, int price);
void cmd_promo(const char *a, int n, const char *b, int p);
void cmd_cart(const char *cid);
void cmd_add(const char *cid, const char *pid, int qty);
void cmd_checkout(const char *cid);
void cmd_query(const char *pid);
void cmd_report(void);

#endif
