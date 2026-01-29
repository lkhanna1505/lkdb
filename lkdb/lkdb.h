#ifndef LKDB_H
#define LKDB_H

#include <stdint.h>

#define LKDB_SUCCESS 0
#define LKDB_INTERNAL_BALANCE_ERR -1001
#define LKDB_LOPSIDED_ERR -1002
#define LKDB_DBNAME_IS_NULL -1003
#define LKDB_FAILED_TO_OPEN_DB_FILE -1004
#define LKDB_FAILED_TO_ALLOC_MEMORY -1005
#define LKDB_UNEXPECTED_EOF -1006

typedef uint8_t lkdb_key_t;
typedef uint8_t lkdb_value_t;

struct node
{
    lkdb_key_t *key;
    lkdb_value_t *value;
    struct node *left;
    struct node *right;
    int diff;
};

struct lkdb
{
    struct node *root;
    uint8_t *dbname;
    uint8_t *journalname;
};

struct lkdb_lookup_result
{
    int found;
    lkdb_value_t *value;
};

struct lkdb *bhai_ek_db_bnao(char *filename);
void bhai_ye_db_delete_kr_do(struct lkdb *db);
void bhai_ye_value_rakhna(struct lkdb *db, char *key, char *value);
void bhai_ye_value_delete_krna(struct lkdb *db, char *key);
struct lkdb_lookup_result *bhai_ye_value_dekhna(struct lkdb *db, char *key);
void bhai_ye_dekhna_aur_delete_krna(struct lkdb_lookup_result *result);
int bhai_db_sahi_toh_hai_na(struct lkdb *db);
void bhai_inorder_print_krna(struct lkdb *db);
int bhai_db_save_kr_do(struct lkdb *db);
int bhai_iska_size_btana(struct lkdb *db);

#endif // LKDB_H