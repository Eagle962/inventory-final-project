/* store.c：商品、批次、購物車、結帳、QUERY、REPORT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

/* 全域變數：整個系統的資料 */
Product *products = NULL;
Cart *carts = NULL;
int promo_on = 0;
char promo_a[ID_LEN];
int promo_n = 0;
char promo_b[ID_LEN];
int promo_p = 0;
int next_batch_id = 1;
int revenue = 0, cogs = 0, gift_cost = 0;

/* ---------- 初始化與釋放 ---------- */

void init_store(void)
{
    products = NULL;
    carts = NULL;
    promo_on = 0;
    next_batch_id = 1;
    revenue = 0;
    cogs = 0;
    gift_cost = 0;
}

/* 釋放所有記憶體，再回到空系統 */
void clear_store(void)
{
    while (products != NULL) {
        Product *p = products;
        products = p->next;
        while (p->head != NULL) {
            Batch *b = p->head;
            p->head = b->next;
            free(b);
        }
        free(p);
    }
    while (carts != NULL) {
        Cart *c = carts;
        carts = c->next;
        while (c->items != NULL) {
            CartItem *it = c->items;
            c->items = it->next;
            free(it);
        }
        free(c);
    }
    init_store();
}

/* ---------- 商品與批次 ---------- */

Product *find_product(const char *pid)
{
    Product *p = products;
    while (p != NULL) {
        if (strcmp(p->id, pid) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

/* 找商品，沒有就照 pid 的順序插入一個新的 */
Product *get_or_create_product(const char *pid, const char *name)
{
    Product *p = find_product(pid);
    Product *np;

    if (p != NULL)
        return p;
    np = malloc(sizeof(Product));
    if (np == NULL)
        exit(1);
    strcpy(np->id, pid);
    strcpy(np->name, name);
    np->price = NO_PRICE;
    np->head = NULL;

    if (products == NULL || strcmp(pid, products->id) < 0) {
        np->next = products;
        products = np;
    } else {
        p = products;
        while (p->next != NULL && strcmp(p->next->id, pid) < 0)
            p = p->next;
        np->next = p->next;
        p->next = np;
    }
    return np;
}

/* 在批次串列最後面加一個批次 */
void add_batch(Product *p, int id, int qty, int unit_cost)
{
    Batch *nb = malloc(sizeof(Batch));
    if (nb == NULL)
        exit(1);
    nb->id = id;
    nb->qty = qty;
    nb->unit_cost = unit_cost;
    nb->next = NULL;

    if (p->head == NULL) {
        p->head = nb;
    } else {
        Batch *last = p->head;
        while (last->next != NULL)
            last = last->next;
        last->next = nb;
    }
}

int product_stock(const Product *p)
{
    int total = 0;
    const Batch *b;
    for (b = p->head; b != NULL; b = b->next)
        total += b->qty;
    return total;
}

/* 從最舊的批次開始拿 qty 個，回傳總成本。批次用完就 free。
   呼叫之前要先確定庫存夠 */
int take_fifo(Product *p, int qty)
{
    int cost = 0;
    while (qty > 0 && p->head != NULL) {
        Batch *b = p->head;
        int take = b->qty;
        if (take > qty)
            take = qty;
        cost += take * b->unit_cost;
        b->qty -= take;
        qty -= take;
        if (b->qty == 0) {
            p->head = b->next;
            free(b);
        }
    }
    return cost;
}

void cmd_price(const char *pid, int price)
{
    Product *p = find_product(pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

void cmd_promo(const char *a, int n, const char *b, int p)
{
    promo_on = 1;
    strcpy(promo_a, a);
    promo_n = n;
    strcpy(promo_b, b);
    promo_p = p;
    printf("OK PROMO\n");
}

/* ---------- 購物車 ---------- */

static Cart *find_cart(const char *cid)
{
    Cart *c = carts;
    while (c != NULL) {
        if (strcmp(c->id, cid) == 0)
            return c;
        c = c->next;
    }
    return NULL;
}

void cmd_cart(const char *cid)
{
    Cart *c = malloc(sizeof(Cart));
    if (c == NULL)
        exit(1);
    strcpy(c->id, cid);
    c->items = NULL;
    c->next = carts;        /* 插在最前面就好，順序不重要 */
    carts = c;
    printf("OK CART %s\n", cid);
}

void cmd_add(const char *cid, const char *pid, int qty)
{
    Cart *c = find_cart(cid);
    CartItem *it, *ni;

    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }
    if (find_product(pid) == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    /* 已經有這個商品就直接加數量 */
    for (it = c->items; it != NULL; it = it->next) {
        if (strcmp(it->pid, pid) == 0) {
            it->qty += qty;
            printf("OK ADD %s %s %d\n", cid, pid, it->qty);
            return;
        }
    }

    /* 沒有的話，照 pid 順序插入新項目 */
    ni = malloc(sizeof(CartItem));
    if (ni == NULL)
        exit(1);
    strcpy(ni->pid, pid);
    ni->qty = qty;
    if (c->items == NULL || strcmp(pid, c->items->pid) < 0) {
        ni->next = c->items;
        c->items = ni;
    } else {
        it = c->items;
        while (it->next != NULL && strcmp(it->next->pid, pid) < 0)
            it = it->next;
        ni->next = it->next;
        it->next = ni;
    }
    printf("OK ADD %s %s %d\n", cid, pid, qty);
}

/* 從串列移除一台購物車並 free (包含裡面的項目) */
static void close_cart(Cart *c)
{
    if (carts == c) {
        carts = c->next;
    } else {
        Cart *prev = carts;
        while (prev->next != c)
            prev = prev->next;
        prev->next = c->next;
    }
    while (c->items != NULL) {
        CartItem *it = c->items;
        c->items = it->next;
        free(it);
    }
    free(c);
}

/* ---------- 結帳 ---------- */

/* 車子裡某個商品的數量，沒有就是 0 */
static int cart_qty(const Cart *c, const char *pid)
{
    const CartItem *it;
    for (it = c->items; it != NULL; it = it->next)
        if (strcmp(it->pid, pid) == 0)
            return it->qty;
    return 0;
}

/* 選贈品：有價格、有庫存，(價格 - 最舊批次成本) 最小；平手選 pid 小的 */
static Product *pick_gift(void)
{
    Product *best = NULL;
    int best_diff = 0;
    Product *p;

    for (p = products; p != NULL; p = p->next) {
        int diff;
        if (p->price == NO_PRICE || p->head == NULL)
            continue;
        diff = p->price - p->head->unit_cost;
        if (best == NULL || diff < best_diff) {     /* 只有更小才換，所以平手留 pid 小的 */
            best = p;
            best_diff = diff;
        }
    }
    return best;
}

void cmd_checkout(const char *cid)
{
    Cart *c = find_cart(cid);
    CartItem *it;
    Product *p;
    int total = 0, cost = 0, gift_total = 0;
    int gifts_wanted, gifts_given = 0;

    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    /* 步驟 1：檢查，第一個錯誤就停 (購物車還是要關掉) */
    for (it = c->items; it != NULL; it = it->next) {
        p = find_product(it->pid);
        if (p->price == NO_PRICE) {
            printf("ERR NO_PRICE\n");
            close_cart(c);
            return;
        }
        if (product_stock(p) < it->qty) {
            printf("ERR INSUFFICIENT %s\n", it->pid);
            close_cart(c);
            return;
        }
    }

    /* 步驟 2：算價錢並印出每一行 */
    printf("RECEIPT %s\n", cid);
    for (it = c->items; it != NULL; it = it->next) {
        int percent = 100;
        int subtotal;
        p = find_product(it->pid);
        if (promo_on && strcmp(it->pid, promo_b) == 0 && cart_qty(c, promo_a) >= promo_n)
            percent = promo_p;
        subtotal = (p->price * it->qty * percent + 50) / 100;
        if (percent == 100)
            printf("  %s x%d @%d = %d\n", it->pid, it->qty, p->price, subtotal);
        else
            printf("  %s x%d @%d *%d%% = %d\n", it->pid, it->qty, p->price, percent, subtotal);
        total += subtotal;
    }

    /* 步驟 3：FIFO 取貨 */
    for (it = c->items; it != NULL; it = it->next)
        cost += take_fifo(find_product(it->pid), it->qty);
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    /* 步驟 4：贈品，每滿 1000 一個 */
    gifts_wanted = total / 1000;
    while (gifts_given < gifts_wanted) {
        Product *g = pick_gift();
        int unit_cost;
        if (g == NULL)
            break;
        unit_cost = g->head->unit_cost;
        take_fifo(g, 1);
        gift_total += unit_cost;
        printf("GIFT %s @%d\n", g->id, unit_cost);
        gifts_given++;
    }
    if (gifts_given == 0)
        printf("GIFT none\n");
    if (gifts_given < gifts_wanted)
        printf("GIFT_SHORT %d\n", gifts_wanted - gifts_given);

    /* 步驟 5：累計 */
    printf("PROFIT %d\n", total - cost - gift_total);
    revenue += total;
    cogs += cost;
    gift_cost += gift_total;

    close_cart(c);
}

/* ---------- QUERY 與 REPORT ---------- */

void cmd_query(const char *pid)
{
    Product *p = find_product(pid);
    Batch *b;

    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    printf("QUERY %s %s price=", p->id, p->name);
    if (p->price == NO_PRICE)
        printf("none");
    else
        printf("%d", p->price);
    printf(" stock=%d\n", product_stock(p));
    for (b = p->head; b != NULL; b = b->next)
        printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->unit_cost);
}

void cmd_report(void)
{
    Product *p;
    Batch *b;

    printf("REPORT\n");
    for (p = products; p != NULL; p = p->next) {
        int stock = product_stock(p);
        int value = 0;
        if (stock <= 0)
            continue;
        for (b = p->head; b != NULL; b = b->next)
            value += b->qty * b->unit_cost;
        printf("  %s stock=%d value=%d\n", p->id, stock, value);
    }
    printf("REVENUE %d\n", revenue);
    printf("COGS %d\n", cogs);
    printf("GIFTCOST %d\n", gift_cost);
    printf("PROFIT %d\n", revenue - cogs - gift_cost);
}
