#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lkdb.h"
#define MAX_INPUT_SIZE 256
#define MAX_DBS 10
void trim_whitespace(char *str)
{
    if (str == NULL)
        return;
    char *start = str;
    while (*start && isspace((unsigned char)*start))
    {
        start++;
    }
    char *end = start + strlen(start) - 1;
    while (end >= start && isspace((unsigned char)*end))
    {
        end--;
    }
    *(end + 1) = '\0';
    if (start != str)
    {
        memmove(str, start, strlen(start) + 1);
    }
}
struct lkdb *get_db_by_name(struct lkdb **dbs, int db_count, char *db_name)
{
    for (int i = 0; i < db_count; i++)
    {
        if (dbs[i] && dbs[i]->dbname && strcmp((char *)dbs[i]->dbname, db_name) == 0)
        {
            return dbs[i];
        }
    }
    return NULL;
}
int main()
{
    struct lkdb *dbs[MAX_DBS] = {NULL};
    int db_count = 0;
    char input[MAX_INPUT_SIZE];
    printf("Bhai, kya karna hai?\n");
    while (1)
    {
        printf("> ");
        if (fgets(input, MAX_INPUT_SIZE, stdin) == NULL)
        {
            break;
        }
        input[strcspn(input, "\n")] = 0;
        trim_whitespace(input);
        const char *create_prefix = "bhai, ek db bnao, jiska naam ho, ";
        if (strncmp(input, create_prefix, strlen(create_prefix)) == 0)
        {
            char db_name[MAX_INPUT_SIZE];
            char *name_part_start = input + strlen(create_prefix);
            strncpy(db_name, name_part_start, MAX_INPUT_SIZE - 1);
            db_name[MAX_INPUT_SIZE - 1] = '\0';
            trim_whitespace(db_name);
            if (strlen(db_name) > 0)
            {
                if (db_count < MAX_DBS)
                {
                    if (get_db_by_name(dbs, db_count, db_name) == NULL)
                    {
                        struct lkdb *new_db = bhai_ek_db_bnao(db_name);
                        if (new_db)
                        {
                            dbs[db_count] = new_db;
                            printf("Bhai, %s database ban gaya!\n", db_name);
                            db_count++;
                        }
                        else
                        {
                            printf("Bhai, database banane mein dikkat hui.\n");
                        }
                    }
                    else
                    {
                        printf("Bhai, %s database pehle se bana hua hai.\n", db_name);
                    }
                }
                else
                {
                    printf("Bhai, zyada database ho gaye! (%d max)\n", MAX_DBS);
                }
            }
            else
            {
                printf("Bhai, database ka naam batao na.\n");
            }
        }
        else if (strncmp(input, "bhai, ye ", strlen("bhai, ye ")) == 0)
        {
            char db_name[MAX_INPUT_SIZE], key[MAX_INPUT_SIZE], value[MAX_INPUT_SIZE];
            const char *mein1_delim = " mein, ";
            const char *mein2_delim = " mein, ";
            const char *rakhna_suffix = " rakhna";
            char *db_name_start = input + strlen("bhai, ye ");
            char *mein1_pos = strstr(db_name_start, mein1_delim);
            if (mein1_pos)
            {
                size_t db_name_len = mein1_pos - db_name_start;
                if (db_name_len > 0 && db_name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, db_name_start, db_name_len);
                    db_name[db_name_len] = '\0';
                    trim_whitespace(db_name);
                    char *key_start = mein1_pos + strlen(mein1_delim);
                    char *mein2_pos = strstr(key_start, mein2_delim);
                    if (mein2_pos)
                    {
                        size_t key_len = mein2_pos - key_start;
                        if (key_len > 0 && key_len < MAX_INPUT_SIZE)
                        {
                            strncpy(key, key_start, key_len);
                            key[key_len] = '\0';
                            trim_whitespace(key);
                            char *value_start = mein2_pos + strlen(mein2_delim);
                            char *rakhna_pos = strstr(value_start, rakhna_suffix);
                            if (rakhna_pos && (rakhna_pos + strlen(rakhna_suffix) == input + strlen(input)))
                            {
                                size_t value_len = rakhna_pos - value_start;
                                if (value_len < MAX_INPUT_SIZE)
                                {
                                    strncpy(value, value_start, value_len);
                                    value[value_len] = '\0';
                                    trim_whitespace(value);
                                    if (strlen(db_name) > 0 && strlen(key) > 0)
                                    {
                                        struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                                        if (db)
                                        {
                                            bhai_ye_value_rakhna(db, key, value);
                                            printf("Bhai, %s mein %s: %s rakh diya!\n", db_name, key, value);
                                        }
                                        else
                                        {
                                            printf("Bhai, %s database nahi mila.\n", db_name);
                                        }
                                    }
                                    else
                                    {
                                        if (strlen(db_name) == 0)
                                            printf("Bhai, database ka naam khali nahi ho sakta.\n");
                                        if (strlen(key) == 0)
                                            printf("Bhai, key khali nahi ho sakti.\n");
                                    }
                                }
                                else
                                {
                                    printf("Bhai, value zyada badi hai.\n");
                                }
                            }
                            else
                            {
                                goto unknown_command;
                            }
                        }
                        else
                        {
                            printf("Bhai, key khali nahi ho sakti ya zyada badi hai.\n");
                        }
                    }
                    else
                    {
                        printf("Bhai, value kaha hai? ('mein, <value> rakhna' format chahiye)\n");
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                printf("Bhai, key kaha hai? ('<db_name> mein, <key> ...' format chahiye)\n");
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " save kr do"))
        {
            char db_name[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *suffix = " save kr do";
            char *name_start = input + strlen(prefix);
            char *save_pos = strstr(name_start, suffix);
            if (save_pos && (save_pos + strlen(suffix) == input + strlen(input)))
            {
                size_t name_len = save_pos - name_start;
                if (name_len > 0 && name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, name_start, name_len);
                    db_name[name_len] = '\0';
                    trim_whitespace(db_name);
                    if (strlen(db_name) > 0)
                    {
                        struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                        if (db)
                        {
                            bhai_db_save_kr_do(db);
                            printf("Bhai, %s save ho gaya!\n", db_name);
                        }
                        else
                        {
                            printf("Bhai, %s database nahi mila.\n", db_name);
                        }
                    }
                    else
                    {
                        printf("Bhai, kis database ko save karna hai? Naam khali hai.\n");
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                goto unknown_command;
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " mein, ") && strstr(input, " dekhna"))
        {
            char db_name[MAX_INPUT_SIZE], key[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *mein_delim = " mein, ";
            const char *dekhna_suffix = " dekhna";
            char *db_name_start = input + strlen(prefix);
            char *mein_pos = strstr(db_name_start, mein_delim);
            if (mein_pos)
            {
                size_t db_name_len = mein_pos - db_name_start;
                if (db_name_len > 0 && db_name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, db_name_start, db_name_len);
                    db_name[db_name_len] = '\0';
                    trim_whitespace(db_name);
                    char *key_start = mein_pos + strlen(mein_delim);
                    char *dekhna_pos = strstr(key_start, dekhna_suffix);
                    if (dekhna_pos && (dekhna_pos + strlen(dekhna_suffix) == input + strlen(input)))
                    {
                        size_t key_len = dekhna_pos - key_start;
                        if (key_len > 0 && key_len < MAX_INPUT_SIZE)
                        {
                            strncpy(key, key_start, key_len);
                            key[key_len] = '\0';
                            trim_whitespace(key);
                            if (strlen(db_name) > 0 && strlen(key) > 0)
                            {
                                struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                                if (db)
                                {
                                    struct lkdb_lookup_result *result = bhai_ye_value_dekhna(db, key);
                                    if (result && result->found)
                                    {
                                        printf("Bhai, %s mein %s ka value: %s\n", db_name, key, (char *)result->value);
                                        bhai_ye_dekhna_aur_delete_krna(result);
                                    }
                                    else
                                    {
                                        printf("Bhai, %s mein %s nahi mila.\n", db_name, key);
                                        if (result)
                                            bhai_ye_dekhna_aur_delete_krna(result);
                                    }
                                }
                                else
                                {
                                    printf("Bhai, %s database nahi mila.\n", db_name);
                                }
                            }
                            else
                            {
                                if (strlen(db_name) == 0)
                                    printf("Bhai, database ka naam khali nahi ho sakta.\n");
                                if (strlen(key) == 0)
                                    printf("Bhai, key khali nahi ho sakti.\n");
                            }
                        }
                        else
                        {
                            printf("Bhai, key khali nahi ho sakti ya zyada badi hai.\n");
                        }
                    }
                    else
                    {
                        goto unknown_command;
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                printf("Bhai, key kaha hai? ('<db_name> mein, <key> dekhna' format chahiye)\n");
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " ka size btana"))
        {
            char db_name[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *suffix = " ka size btana";
            char *name_start = input + strlen(prefix);
            char *size_pos = strstr(name_start, suffix);
            if (size_pos && (size_pos + strlen(suffix) == input + strlen(input)))
            {
                size_t name_len = size_pos - name_start;
                if (name_len > 0 && name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, name_start, name_len);
                    db_name[name_len] = '\0';
                    trim_whitespace(db_name);
                    if (strlen(db_name) > 0)
                    {
                        struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                        if (db)
                        {
                            int size = bhai_iska_size_btana(db);
                            printf("Bhai, %s ka size: %d\n", db_name, size);
                        }
                        else
                        {
                            printf("Bhai, %s database nahi mila.\n", db_name);
                        }
                    }
                    else
                    {
                        printf("Bhai, kis database ka size batana hai? Naam khali hai.\n");
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                goto unknown_command;
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " sahi toh hai na"))
        {
            char db_name[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *suffix = " sahi toh hai na";
            char *name_start = input + strlen(prefix);
            char *sahi_pos = strstr(name_start, suffix);
            if (sahi_pos && (sahi_pos + strlen(suffix) == input + strlen(input)))
            {
                size_t name_len = sahi_pos - name_start;
                if (name_len > 0 && name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, name_start, name_len);
                    db_name[name_len] = '\0';
                    trim_whitespace(db_name);
                    if (strlen(db_name) > 0)
                    {
                        struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                        if (db)
                        {
                            int ok = bhai_db_sahi_toh_hai_na(db);
                            printf("Bhai, %s %s!\n", db_name, ok == 0 ? "sahi hai" : "sahi nahi hai");
                        }
                        else
                        {
                            printf("Bhai, %s database nahi mila.\n", db_name);
                        }
                    }
                    else
                    {
                        printf("Bhai, kis database ke bare mein puch rahe ho? Naam khali hai.\n");
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                goto unknown_command;
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " ka inorder print krna"))
        {
            char db_name[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *suffix = " ka inorder print krna";
            char *name_start = input + strlen(prefix);
            char *inorder_pos = strstr(name_start, suffix);
            if (inorder_pos && (inorder_pos + strlen(suffix) == input + strlen(input)))
            {
                size_t name_len = inorder_pos - name_start;
                if (name_len > 0 && name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, name_start, name_len);
                    db_name[name_len] = '\0';
                    trim_whitespace(db_name);
                    if (strlen(db_name) > 0)
                    {
                        struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                        if (db)
                        {
                            printf("Bhai, %s ka inorder data:\n", db_name);
                            bhai_inorder_print_krna(db);
                        }
                        else
                        {
                            printf("Bhai, %s database nahi mila.\n", db_name);
                        }
                    }
                    else
                    {
                        printf("Bhai, kis database ko print karna hai? Naam khali hai.\n");
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                goto unknown_command;
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " mein, ") && strstr(input, " dekhna aur delete krna"))
        {
            char db_name[MAX_INPUT_SIZE], key[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *mein_delim = " mein, ";
            const char *del_suffix = " dekhna aur delete krna";
            char *db_name_start = input + strlen(prefix);
            char *mein_pos = strstr(db_name_start, mein_delim);
            if (mein_pos)
            {
                size_t db_name_len = mein_pos - db_name_start;
                if (db_name_len > 0 && db_name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, db_name_start, db_name_len);
                    db_name[db_name_len] = '\0';
                    trim_whitespace(db_name);
                    char *key_start = mein_pos + strlen(mein_delim);
                    char *del_pos = strstr(key_start, del_suffix);
                    if (del_pos && (del_pos + strlen(del_suffix) == input + strlen(input)))
                    {
                        size_t key_len = del_pos - key_start;
                        if (key_len > 0 && key_len < MAX_INPUT_SIZE)
                        {
                            strncpy(key, key_start, key_len);
                            key[key_len] = '\0';
                            trim_whitespace(key);
                            if (strlen(db_name) > 0 && strlen(key) > 0)
                            {
                                struct lkdb *db = get_db_by_name(dbs, db_count, db_name);
                                if (db)
                                {
                                    struct lkdb_lookup_result *result = bhai_ye_value_dekhna(db, key);
                                    if (result && result->found)
                                    {
                                        printf("Bhai, %s mein %s ka value tha: %s\n", db_name, key, (char *)result->value);
                                        bhai_ye_value_delete_krna(db, key);
                                        printf("Bhai, %s mein %s delete ho gaya!\n", db_name, key);
                                        bhai_ye_dekhna_aur_delete_krna(result);
                                    }
                                    else
                                    {
                                        printf("Bhai, %s mein %s nahi mila delete karne ke liye.\n", db_name, key);
                                        if (result)
                                            bhai_ye_dekhna_aur_delete_krna(result);
                                    }
                                }
                                else
                                {
                                    printf("Bhai, %s database nahi mila.\n", db_name);
                                }
                            }
                            else
                            {
                                if (strlen(db_name) == 0)
                                    printf("Bhai, database ka naam khali nahi ho sakta.\n");
                                if (strlen(key) == 0)
                                    printf("Bhai, key khali nahi ho sakti.\n");
                            }
                        }
                        else
                        {
                            printf("Bhai, key khali nahi ho sakti ya zyada badi hai.\n");
                        }
                    }
                    else
                    {
                        goto unknown_command;
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                printf("Bhai, key kaha hai? ('<db_name> mein, <key> dekhna aur delete krna' format chahiye)\n");
            }
        }
        else if (strncmp(input, "bhai, ", strlen("bhai, ")) == 0 && strstr(input, " delete kr do"))
        {
            char db_name[MAX_INPUT_SIZE];
            const char *prefix = "bhai, ";
            const char *suffix = " delete kr do";
            char *name_start = input + strlen(prefix);
            char *delete_pos = strstr(name_start, suffix);
            if (delete_pos && (delete_pos + strlen(suffix) == input + strlen(input)))
            {
                size_t name_len = delete_pos - name_start;
                if (name_len > 0 && name_len < MAX_INPUT_SIZE)
                {
                    strncpy(db_name, name_start, name_len);
                    db_name[name_len] = '\0';
                    trim_whitespace(db_name);
                    if (strlen(db_name) > 0)
                    {
                        int found_idx = -1;
                        struct lkdb *db_to_delete = NULL;
                        for (int i = 0; i < db_count; i++)
                        {
                            if (dbs[i] && dbs[i]->dbname && strcmp((char *)dbs[i]->dbname, db_name) == 0)
                            {
                                db_to_delete = dbs[i];
                                found_idx = i;
                                break;
                            }
                        }
                        if (db_to_delete)
                        {
                            bhai_ye_db_delete_kr_do(db_to_delete);
                            for (int j = found_idx; j < db_count - 1; j++)
                            {
                                dbs[j] = dbs[j + 1];
                            }
                            dbs[db_count - 1] = NULL;
                            db_count--;
                            printf("Bhai, %s database delete ho gaya!\n", db_name);
                        }
                        else
                        {
                            printf("Bhai, %s database nahi mila delete karne ke liye.\n", db_name);
                        }
                    }
                    else
                    {
                        printf("Bhai, kis database ko delete karna hai? Naam khali hai.\n");
                    }
                }
                else
                {
                    printf("Bhai, database ka naam khali nahi ho sakta ya zyada bada hai.\n");
                }
            }
            else
            {
                goto unknown_command;
            }
        }
        else if (strcmp(input, "bye bye bhai") == 0)
        {
            printf("Theek hai bhai, bye bye!\n");
            break;
        }
        else
        {
        unknown_command:
            printf("Bhai, samajh nahi aaya. Kya bol rahe ho?\n");
            printf("Commands ye hain:\n");
            printf("  bhai, ek db bnao, jiska naam ho, <db_name>\n");
            printf("  bhai, ye <db_name> mein, <key> mein, <value> rakhna\n");
            printf("  bhai, <db_name> save kr do\n");
            printf("  bhai, <db_name> mein, <key> dekhna\n");
            printf("  bhai, <db_name> ka size btana\n");
            printf("  bhai, <db_name> sahi toh hai na\n");
            printf("  bhai, <db_name> ka inorder print krna\n");
            printf("  bhai, <db_name> mein, <key> dekhna aur delete krna\n");
            printf("  bhai, <db_name> delete kr do\n");
            printf("  bye bye bhai\n");
        }
    }
    // printf("Bhai, program band karne se pehle bache hue DB delete kar raha hoon...\n");
    // for (int i = 0; i < db_count; i++)
    // {
    //     if (dbs[i])
    //     {
    //         printf("Deleting %s...\n", dbs[i]->dbname ? (char *)dbs[i]->dbname : "Unnamed DB");
    //         bhai_ye_db_delete_kr_do(dbs[i]);
    //         dbs[i] = NULL;
    //     }
    // }
    return 0;
}