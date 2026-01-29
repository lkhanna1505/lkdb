#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>  
#include <limits.h> 
#include "lkdb.h"
static int insert(lkdb_key_t *key, lkdb_value_t *value, struct node **rp);
static int remove_root(struct node **rp);
static int remove_(lkdb_key_t *key, struct node **rp);
static int truncate_transaction_file(struct lkdb *avl);
static struct node *avl_search(lkdb_key_t *key, struct node *root);
static int add_transaction(struct lkdb *avl, uint8_t op, lkdb_key_t *key, lkdb_value_t *value);
uint32_t crc32_table[256];
void generate_CRC32_table()
{
    uint32_t c;
    for (int i = 0; i < 256; i++)
    {
        c = i;
        for (int j = 0; j < 8; j++)
        {
            if (c & 1)
            {
                c = 0xEDB88320L ^ (c >> 1);
            }
            else
            {
                c = c >> 1;
            }
        }
        crc32_table[i] = c;
    }
}
uint32_t calc_CRC32(const unsigned char *buf, int len, uint32_t prev_crc)
{
    uint32_t crc = ~prev_crc;
    while (len--)
    {
        crc = crc32_table[(crc ^ *buf++) & 0xFF] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFF;
}
uint32_t key_and_value_CRC32(const lkdb_key_t *k, int klen, const lkdb_value_t *v, int vlen)
{
    uint32_t crc = 0;
    crc = calc_CRC32((const unsigned char *)k, klen, crc);
    crc = calc_CRC32((const unsigned char *)v, vlen, crc);
    return crc;
}
static int fwrite_str(const uint8_t *s, FILE *file)
{
    size_t itemsWritten = fwrite(s, strlen((const char *)s), 1, file);
    if (itemsWritten != 1)
    {
        return -1;
    }
    return 1;
}
static int fwrite_uint32_t(uint32_t value, FILE *file)
{
    size_t itemsWritten = fwrite(&value, sizeof(uint32_t), 1, file);
    if (itemsWritten != 1)
    {
        return -11;
    }
    return 1;
}
static int fwrite_uint8_t(uint8_t value, FILE *file)
{
    size_t itemsWritten = fwrite(&value, sizeof(uint8_t), 1, file);
    if (itemsWritten != 1)
    {
        return -11;
    }
    return 1;
}
static int fread_str(uint8_t **v, uint32_t l, FILE *file)
{
    if (l == 0)
        return -1;
    *v = malloc(l + 1);
    if (*v == NULL)
        return -1; 
    size_t itemsRead = fread(*v, l, 1, file);
    if (itemsRead != 1)
    {
        free(*v);
        *v = NULL;
        return -1;
    }
    (*v)[l] = 0; 
    return 1;
}
static int fread_uint32_t(uint32_t *value, FILE *file)
{
    size_t itemsRead = fread(value, sizeof(uint32_t), 1, file);
    if (itemsRead != 1)
    {
        return -1;
    }
    return 1;
}
static int fread_uint8_t(uint8_t *value, FILE *file)
{
    size_t itemsRead = fread(value, sizeof(uint8_t), 1, file);
    if (itemsRead != 1)
    {
        return -1;
    }
    return 1;
}
static void save_tree_to_disk(struct node *root, FILE *file)
{
    uint32_t l;
    uint32_t magic = 0x42473000;
    fwrite_uint32_t(magic, file);
    if (root == NULL)
    {
        l = 0;
        fwrite_uint32_t(l, file); 
        return;
    }
    l = strlen((const char *)root->key); 
    fwrite_uint32_t(l, file);
    fwrite_str(root->key, file);
    l = strlen((const char *)root->value); 
    fwrite_uint32_t(l, file);
    fwrite_str(root->value, file);
    fwrite_uint32_t(key_and_value_CRC32(root->key, strlen((const char *)root->key), root->value, strlen((const char *)root->value)), file);
    uint32_t diff_u32 = (uint32_t)root->diff; 
    fwrite_uint32_t(diff_u32, file);
    save_tree_to_disk(root->left, file);
    save_tree_to_disk(root->right, file);
}
int bhai_db_save_kr_do(struct lkdb *avl)
{
    if (avl == NULL)
    {
        fprintf(stderr, "Error: Database pointer is NULL.\n");
        return LKDB_DBNAME_IS_NULL;
    }
    if (avl->dbname == NULL)
    {
        fprintf(stderr, "Error: Database name is NULL.\n");
        return LKDB_DBNAME_IS_NULL;
    }
    FILE *file = fopen((const char *)avl->dbname, "wb"); 
    if (!file)
    {
        fprintf(stderr, "Error: Failed to open database file for writing: %s\n", avl->dbname);
        return LKDB_FAILED_TO_OPEN_DB_FILE;
    }
    save_tree_to_disk(avl->root, file);
    if (fclose(file) != 0)
    {
        fprintf(stderr, "Error: Failed to close database file: %s\n", avl->dbname);
    }
    if (truncate_transaction_file(avl) != LKDB_SUCCESS)
    {
        fprintf(stderr, "Error: failed to truncate journal file after saving.\n");
    }
    return LKDB_SUCCESS;
}
static struct node *load_tree_from_disk(FILE *file)
{
    uint32_t l, crc_calculated, crc_from_file;
    lkdb_key_t *v_key = NULL;
    lkdb_value_t *v_value = NULL;
    uint32_t magic;
    if (fread_uint32_t(&magic, file) < 0 || magic != 0x42473000)
        return NULL; 
    if (fread_uint32_t(&l, file) < 0)
        return NULL; 
    if (l == 0)
        return NULL; 
    if (fread_str(&v_key, l, file) < 0) 
        return NULL;
    if (fread_uint32_t(&l, file) < 0)
    { 
        free(v_key);
        return NULL;
    }
    if (fread_str(&v_value, l, file) < 0)
    { 
        free(v_key);
        return NULL;
    }
    if (fread_uint32_t(&crc_from_file, file) < 0)
    { 
        free(v_key);
        free(v_value);
        return NULL;
    }
    crc_calculated = key_and_value_CRC32(v_key, strlen((const char *)v_key), v_value, strlen((const char *)v_value));
    if (crc_calculated != crc_from_file)
    {
        fprintf(stderr, "CRC mismatch for key: %s\n", (const char *)v_key); 
        free(v_key);
        free(v_value);
        return NULL; 
    }
    struct node *new_node = malloc(sizeof *new_node);
    if (!new_node)
    {
        perror("Failed to allocate memory for node");
        free(v_key);
        free(v_value); 
        return NULL;
    }
    new_node->key = v_key;     
    new_node->value = v_value; 
    uint32_t diff_u32;
    if (fread_uint32_t(&diff_u32, file) < 0)
    { 
        free(new_node->key);
        free(new_node->value);
        free(new_node);
        return NULL;
    }
    new_node->diff = (int)diff_u32; 
    new_node->left = load_tree_from_disk(file);
    new_node->right = load_tree_from_disk(file);
    return new_node;
}
static int load_avl_tree(struct lkdb *avl, const char *filename)
{
    FILE *file = fopen(filename, "rb"); 
    if (!file)
    {
        if (errno == ENOENT)
            return LKDB_SUCCESS;
        fprintf(stderr, "Error: Failed to open database file for reading: %s\n", filename);
        return LKDB_FAILED_TO_OPEN_DB_FILE;
    }
    avl->root = load_tree_from_disk(file);
    fgetc(file); 
    if (!feof(file))
    {
        fprintf(stderr, "Warning: Remaining data in database file %s after loading tree. File might be corrupted.\n", filename);
    }
    fclose(file);
    return LKDB_SUCCESS; 
}
static int truncate_transaction_file(struct lkdb *avl)
{
    if (avl == NULL || avl->journalname == NULL)
        return LKDB_DBNAME_IS_NULL;
    FILE *file = fopen((const char *)avl->journalname, "wb"); 
    if (!file)
    {
        fprintf(stderr, "Error: Failed to open journal file for truncation: %s\n", avl->journalname);
        return LKDB_FAILED_TO_OPEN_DB_FILE;
    }
    fclose(file);
    return LKDB_SUCCESS;
}
static int add_transaction(struct lkdb *avl, uint8_t op, lkdb_key_t *key, lkdb_value_t *value)
{
    if (avl == NULL || avl->journalname == NULL)
        return LKDB_DBNAME_IS_NULL;
    if (key == NULL)
        return LKDB_INTERNAL_BALANCE_ERR; 
    if (op == 43 && value == NULL)
    {
        fprintf(stderr, "Error: Value is NULL for insert transaction.\n");
        return LKDB_INTERNAL_BALANCE_ERR;
    }
    FILE *file = fopen((const char *)avl->journalname, "ab"); 
    if (!file)
    {
        fprintf(stderr, "Error: Failed to open journal file for writing: %s\n", avl->journalname);
        return LKDB_FAILED_TO_OPEN_DB_FILE;
    }
    fwrite_uint8_t(op, file);
    fwrite_uint32_t((uint32_t)strlen((const char *)key), file); 
    fwrite_str(key, file);
    if (op == 43) 
    {
        fwrite_uint32_t((uint32_t)strlen((const char *)value), file); 
        fwrite_str(value, file);
    }
    fclose(file);
    return 0;
}
static int apply_all_transactions(struct lkdb *avl)
{
    if (avl == NULL || avl->journalname == NULL)
        return LKDB_DBNAME_IS_NULL;
    uint32_t l;
    lkdb_key_t *key = NULL;
    lkdb_value_t *value = NULL;                                
    FILE *file = fopen((const char *)avl->journalname, "r+b"); 
    if (!file)
    {
        if (errno == ENOENT)
            return LKDB_SUCCESS;
        fprintf(stderr, "Error: Failed to open journal file for reading: %s\n", avl->journalname);
        return LKDB_FAILED_TO_OPEN_DB_FILE;
    }
    uint8_t op;
    int result = LKDB_SUCCESS;
    while (1)
    {
        if (fread_uint8_t(&op, file) < 0)
        {
            if (feof(file))
                break;                    
            result = LKDB_UNEXPECTED_EOF; 
            break;
        }
        if (fread_uint32_t(&l, file) < 0)
        {
            if (feof(file))
            {
                result = LKDB_UNEXPECTED_EOF;
                break;
            }                             
            result = LKDB_UNEXPECTED_EOF; 
            break;
        }
        if (fread_str(&key, l, file) < 0) 
        {
            if (feof(file))
            {
                result = LKDB_UNEXPECTED_EOF;
                break;
            }                             
            result = LKDB_UNEXPECTED_EOF; 
            break;
        }
        if (op == 43) 
        {
            if (fread_uint32_t(&l, file) < 0)
            {
                free(key);
                key = NULL;
                if (feof(file))
                {
                    result = LKDB_UNEXPECTED_EOF;
                    break;
                }                             
                result = LKDB_UNEXPECTED_EOF; 
                break;
            }
            if (fread_str(&value, l, file) < 0) 
            {
                free(key);
                key = NULL;
                if (feof(file))
                {
                    result = LKDB_UNEXPECTED_EOF;
                    break;
                }                             
                result = LKDB_UNEXPECTED_EOF; 
                break;
            }
            insert(key, value, &avl->root); 
            free(key);
            free(value);
            key = NULL;
            value = NULL; 
        }
        else 
        {
            remove_(key, &avl->root); 
            free(key);
            key = NULL; 
        }
    }
    fclose(file);
    if (result == LKDB_SUCCESS)
    {
        if (truncate_transaction_file(avl) != LKDB_SUCCESS)
        {
            fprintf(stderr, "Warning: Failed to truncate journal file after applying transactions.\n");
        }
    }
    else
    {
        fprintf(stderr, "Error applying transactions (%d). Journal file not truncated.\n", result);
    }
    free(key);
    free(value);
    return result;
}
static inline int max(int a, int b) { return a > b ? a : b; }
static inline int min(int a, int b) { return a < b ? a : b; }
static inline void fix_diffs_right(int *ap, int *bp)
{
    int a = *ap, b = *bp, k = (b > 0) * b;
    *ap = k + (a - b) + 1;
    *bp = max(b, k + a + 1) + 1;
}
static inline void fix_diffs_left(int *ap, int *bp)
{
    int a = *ap, b = *bp, k = (b < 0) * b;
    *ap = k + (a - b) - 1;
    *bp = min(b, k + a - 1) - 1;
}
static inline void rotate_right(struct node **rp)
{
    struct node *a = *rp, *b = a->left;
    a->left = b->right;
    b->right = a;
    fix_diffs_right(&a->diff, &b->diff);
    *rp = b;
}
static inline void rotate_left(struct node **rp)
{
    struct node *a = *rp, *b = a->right;
    a->right = b->left;
    b->left = a;
    fix_diffs_left(&a->diff, &b->diff);
    *rp = b;
}
static inline int balance(struct node **rp)
{
    struct node *a = *rp;
    if (a == NULL)
        return 0; 
    if (a->diff == 2)
    {
        if (a->right == NULL)
        {
            return 0;
        } 
        if (a->right->diff == -1)
            rotate_right(&a->right);
        rotate_left(rp);
        return 1;
    }
    else if (a->diff == -2)
    {
        if (a->left == NULL)
        {
            return 0;
        } 
        if (a->left->diff == 1)
            rotate_left(&a->left);
        rotate_right(rp);
        return 1;
    }
    return 0;
}
static int insert_leaf(lkdb_key_t *key, lkdb_value_t *value, struct node **rp)
{
    struct node *a = (*rp = malloc(sizeof *a));
    if (a == NULL)
        return LKDB_FAILED_TO_ALLOC_MEMORY;
    a->left = a->right = NULL;
    a->diff = 0; 
    a->key = (lkdb_key_t *)strdup((const char *)key);
    a->value = (lkdb_value_t *)strdup((const char *)value);
    if (a->key == NULL || a->value == NULL)
    {                   
        free(a->key);   
        free(a->value); 
        free(a);
        *rp = NULL; 
        return LKDB_FAILED_TO_ALLOC_MEMORY;
    }
    return 1; 
}
static int insert(lkdb_key_t *key, lkdb_value_t *value, struct node **rp)
{
    struct node *a = *rp;
    if (a == NULL)
        return insert_leaf(key, value, rp);
    int cmp = strcmp((const char *)key, (const char *)a->key);
    if (cmp == 0)
    {
        free(a->value);
        a->value = (lkdb_value_t *)strdup((const char *)value);
        if (a->value == NULL)
            return LKDB_FAILED_TO_ALLOC_MEMORY; 
        return 0;                               
    }
    int delta = 0; 
    if (cmp > 0)
    {
        delta = insert(key, value, &a->right);
        if (delta == LKDB_FAILED_TO_ALLOC_MEMORY)
            return LKDB_FAILED_TO_ALLOC_MEMORY; 
        if (delta)
            a->diff++;
    }
    else
    { 
        delta = insert(key, value, &a->left);
        if (delta == LKDB_FAILED_TO_ALLOC_MEMORY)
            return LKDB_FAILED_TO_ALLOC_MEMORY; 
        if (delta)
            a->diff--;
    }
    if (delta)
    { 
        if (a->diff == 0)
            return 0; 
        if (abs(a->diff) == 1)
            return 1; 
        balance(rp);  
        return 0;     
    }
    return 0; 
}
static int unlink_left(struct node **rp, struct node **lp)
{
    struct node *a = *rp;
    if (a == NULL)
        return 0; 
    if (a->left == NULL)
    {
        *rp = a->right; 
        *lp = a;        
        return 1;       
    }
    if (unlink_left(&a->left, lp))
    {              
        a->diff++; 
        if (a->diff == 0)
            return 1; 
        if (abs(a->diff) == 2)
            return balance(rp) && (*rp)->diff == 0; 
        return 0;                                   
    }
    return 0; 
}
static int remove_root(struct node **rp)
{
    struct node *a = *rp;
    if (a == NULL)
        return 0; 
    if (a->left == NULL || a->right == NULL)
    {
        *rp = a->right == NULL ? a->left : a->right; 
        free(a->key);
        free(a->value);
        free(a);
        return 1; 
    }
    struct node *successor;
    int delta = unlink_left(&a->right, &successor); 
    successor->left = a->left;
    successor->right = a->right; 
    successor->diff = a->diff;   
    free(a->key);
    free(a->value);
    free(a); 
    *rp = successor; 
    if (delta)
    {
        successor->diff--; 
        if (successor->diff == 0)
            return 1; 
        if (abs(successor->diff) == 2)
            return balance(rp) && (*rp)->diff == 0; 
        return 0;                                   
    }
    return 0; 
}
static int remove_(lkdb_key_t *key, struct node **rp)
{
    struct node *a = *rp;
    if (a == NULL)
        return 0; 
    int cmp = strcmp((const char *)key, (const char *)a->key);
    if (cmp == 0)
        return remove_root(rp); 
    int delta = 0; 
    if (cmp > 0)
    {
        delta = remove_(key, &a->right);
        if (delta)
            a->diff--; 
    }
    else
    { 
        delta = remove_(key, &a->left);
        if (delta)
            a->diff++; 
    }
    if (delta)
    { 
        if (a->diff == 0)
            return 1; 
        if (abs(a->diff) == 1)
            return 0;            
        balance(rp);             
        return (*rp)->diff == 0; 
    }
    return 0; 
}
static void free_(struct node *a)
{
    if (a == NULL)
        return;
    free_(a->left);
    free_(a->right);
    free(a->key);   
    free(a->value); 
    free(a);        
}
static struct node *leaf_left(struct node *root)
{
    if (root == NULL)
        return NULL;
    leaf_left(root->left);
    return root;
}
static struct node *leaf_right(struct node *root)
{
    if (root == NULL)
        return NULL;
    leaf_right(root->right);
    return root;
}
static int valid(struct node *a)
{
    if (a == NULL)
        return 0; 
    int lh = valid(a->left);
    if (lh < 0) 
        return lh;
    int rh = valid(a->right);
    if (rh < 0) 
        return rh;
    int calculated_diff = rh - lh;
    if (calculated_diff != a->diff)
        return LKDB_INTERNAL_BALANCE_ERR;
    if (abs(calculated_diff) > 1)
        return LKDB_LOPSIDED_ERR;
    return max(lh, rh) + 1; 
}
static void inorder(struct node *root)
{
    if (root == NULL)
        return;
    inorder(root->left);
    if (root->key != NULL && root->value != NULL)
    {
        printf("Key: %s, Value: %s (diff: %d)\n", (const char *)root->key, (const char *)root->value, root->diff);
    }
    inorder(root->right);
}
static int inorder_count(struct node *root)
{
    if (root == NULL)
        return 0;
    return inorder_count(root->left) + 1 + inorder_count(root->right);
}
struct lkdb *bhai_ek_db_bnao(char *filename) 
{
    struct lkdb *avl = malloc(sizeof *avl);
    if (avl == NULL)
        return NULL;
    avl->root = NULL;
    if (filename == NULL || strlen(filename) == 0) 
    {
        avl->dbname = NULL;
        avl->journalname = NULL;
        static int crc_table_initialized = 0;
        if (!crc_table_initialized)
        {
            generate_CRC32_table();
            crc_table_initialized = 1;
        }
        return avl; 
    }
    else
    {
        avl->dbname = (uint8_t *)strdup((const char *)filename);
        if (avl->dbname == NULL)
        {
            free(avl);
            return NULL;
        } 
        avl->journalname = (uint8_t *)malloc(strlen((const char *)filename) + 5); 
        if (avl->journalname != NULL)
            sprintf((char *)avl->journalname, "%s%s", (const char *)filename, ".jnl");
        else
        {
            free(avl->dbname);
            free(avl);
            return NULL; 
        }
    }
    if (avl->dbname != NULL)
    {
        int load_result = load_avl_tree(avl, (const char *)avl->dbname);
        if (load_result != LKDB_SUCCESS && load_result != LKDB_FAILED_TO_OPEN_DB_FILE)
        {
            fprintf(stderr, "Error loading database from file: %d\n", load_result);
            if (avl->root)
                free_(avl->root);
            avl->root = NULL; 
            free(avl->dbname);
            free(avl->journalname);
            free(avl);
            return NULL;
        }
        int apply_result = apply_all_transactions(avl);
        if (apply_result != LKDB_SUCCESS)
        {
            fprintf(stderr, "Error applying journal transactions: %d\n", apply_result);
            if (avl->root)
                free_(avl->root);
            avl->root = NULL;
            free(avl->dbname);
            free(avl->journalname);
            free(avl);
            return NULL;
        }
    }
    static int crc_table_initialized = 0;
    if (!crc_table_initialized)
    {
        generate_CRC32_table();
        crc_table_initialized = 1;
    }
    return avl;
}
void bhai_ye_db_delete_kr_do(struct lkdb *db)
{
    if (db == NULL)
        return;
    free_(db->root);
    db->root = NULL; 
    if (db->dbname != NULL)
    {
        remove((const char *)db->dbname); 
        free(db->dbname);
        db->dbname = NULL;
    }
    if (db->journalname != NULL)
    {
        remove((const char *)db->journalname); 
        free(db->journalname);
        db->journalname = NULL;
    }
    free(db);
}
void bhai_ye_value_rakhna(struct lkdb *db, char *key, char *value) 
{
    if (db == NULL || key == NULL || value == NULL)
        return;
    if (strlen((const char *)key) == 0)
    {
        fprintf(stderr, "Warning: Cannot insert empty key.\n");
        return;
    } 
    if (strlen((const char *)value) == 0)
    {
        fprintf(stderr, "Warning: Cannot insert empty value.\n");
    } 
    if (db->journalname != NULL)
        add_transaction(db, 43, (lkdb_key_t *)key, (lkdb_value_t *)value);
    insert((lkdb_key_t *)key, (lkdb_value_t *)value, &db->root);
}
void bhai_ye_value_delete_krna(struct lkdb *db, char *key) 
{
    if (db == NULL || key == NULL)
        return;
    if (strlen((const char *)key) == 0)
    {
        fprintf(stderr, "Warning: Cannot delete empty key.\n");
        return;
    } 
    if (db->journalname != NULL)
        add_transaction(db, 45, (lkdb_key_t *)key, NULL); 
    remove_((lkdb_key_t *)key, &db->root);
}
struct lkdb_lookup_result *bhai_ye_value_dekhna(struct lkdb *db, char *key) 
{
    struct lkdb_lookup_result *r = malloc(sizeof *r);
    if (!r)
        return NULL;
    if (db == NULL || key == NULL || strlen((const char *)key) == 0)
    { 
        r->found = 0;
        r->value = NULL;
        return r;
    }
    struct node *n = avl_search((lkdb_key_t *)key, db->root);
    if (n == NULL)
    {
        r->found = 0;
        r->value = NULL;
    }
    else
    {
        r->found = 1;
        r->value = (lkdb_value_t *)strdup((const char *)n->value);
        if (r->value == NULL)
        { 
            free(r);
            r = NULL; 
            return NULL;
        }
    }
    return r;
}
void bhai_ye_dekhna_aur_delete_krna(struct lkdb_lookup_result *r)
{
    if (r == NULL)
        return;
    free(r->value); 
    free(r);
}
int bhai_db_sahi_toh_hai_na(struct lkdb *db)
{
    if (db == NULL)
        return LKDB_DBNAME_IS_NULL; 
    return valid(db->root);
}
void bhai_inorder_print_krna(struct lkdb *db)
{
    if (db == NULL)
    {
        printf("Bhai, database NULL hai.\n");
        return;
    }                                
    printf("-- Inorder Print --\n"); 
    if (db->root == NULL)
    {
        printf("Empty!\n");
        return;
    }
    inorder(db->root); 
    printf("------------------\n");
}
int bhai_iska_size_btana(struct lkdb *db)
{
    if (db == NULL)
        return 0; 
    if (db->root == NULL)
        return 0;
    return inorder_count(db->root);
}
static struct node *avl_search(lkdb_key_t *key, struct node *root)
{
    if (root == NULL || key == NULL) 
        return NULL;
    int cmp = strcmp((const char *)key, (const char *)root->key);
    if (cmp == 0)
        return root;
    else if (cmp < 0)
        return avl_search(key, root->left);
    else
        return avl_search(key, root->right);
}