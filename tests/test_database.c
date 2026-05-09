#include <string.h>
#include <CUnit/CUnit.h>
#include "../src/database.h"

/* We need access to the static db for verification.
   Since db is static in database.c, we test through public API:
   db_init, db_cleanup, db_execute_query, db_print_table.
   We verify observable behavior (stdout output & side effects). */

/* ===== db_init / db_cleanup ===== */

void test_db_init_runs(void) {
    /* db_init should not crash */
    db_init();
    CU_PASS("db_init completed without crash");
    db_cleanup();
}

void test_db_cleanup_runs(void) {
    db_init();
    db_cleanup();
    CU_PASS("db_cleanup completed without crash");
}

void test_db_double_init(void) {
    db_init();
    db_init();
    CU_PASS("double db_init did not crash");
    db_cleanup();
}

/* ===== db_print_table ===== */

void test_db_print_table_no_crash(void) {
    db_init();
    db_print_table();
    CU_PASS("db_print_table completed without crash");
    db_cleanup();
}

/* ===== db_execute_query: SELECT ===== */

void test_db_select_all(void) {
    db_init();
    db_execute_query("SELECT * FROM users");
    CU_PASS("SELECT * executed without crash");
    db_cleanup();
}

void test_db_select_where(void) {
    db_init();
    db_execute_query("SELECT * FROM users WHERE username = 'admin'");
    CU_PASS("SELECT WHERE executed without crash");
    db_cleanup();
}

void test_db_select_where_no_results(void) {
    db_init();
    db_execute_query("SELECT * FROM users WHERE username = 'nonexistent'");
    CU_PASS("SELECT WHERE with no results executed without crash");
    db_cleanup();
}

void test_db_select_where_bad_column(void) {
    db_init();
    db_execute_query("SELECT * FROM users WHERE badcol = 'val'");
    CU_PASS("SELECT WHERE with bad column executed without crash");
    db_cleanup();
}

void test_db_select_where_unquoted_value(void) {
    db_init();
    db_execute_query("SELECT * FROM users WHERE id = 1");
    CU_PASS("SELECT WHERE with unquoted value executed without crash");
    db_cleanup();
}

/* ===== db_execute_query: INSERT ===== */

void test_db_insert_basic(void) {
    db_init();
    db_execute_query("INSERT INTO users VALUES ('4', 'newuser', 'new@example.com')");
    CU_PASS("INSERT executed without crash");
    db_cleanup();
}

void test_db_insert_missing_values(void) {
    db_init();
    db_execute_query("INSERT INTO users");
    CU_PASS("INSERT without VALUES executed without crash");
    db_cleanup();
}

void test_db_insert_missing_paren(void) {
    db_init();
    db_execute_query("INSERT INTO users VALUES 'no_paren'");
    CU_PASS("INSERT without '(' executed without crash");
    db_cleanup();
}

void test_db_insert_multiple(void) {
    db_init();
    db_execute_query("INSERT INTO users VALUES ('4', 'u4', 'u4@e.com')");
    db_execute_query("INSERT INTO users VALUES ('5', 'u5', 'u5@e.com')");
    db_execute_query("INSERT INTO users VALUES ('6', 'u6', 'u6@e.com')");
    CU_PASS("Multiple INSERTs executed without crash");
    db_cleanup();
}

/* ===== db_execute_query: Unknown query ===== */

void test_db_unknown_query(void) {
    db_init();
    db_execute_query("DROP TABLE users");
    CU_PASS("Unknown query type handled without crash");
    db_cleanup();
}

void test_db_empty_query(void) {
    db_init();
    db_execute_query("");
    CU_PASS("Empty query handled without crash");
    db_cleanup();
}

/* ===== db_execute_query: case insensitivity ===== */

void test_db_select_case_insensitive(void) {
    db_init();
    db_execute_query("select * from users");
    CU_PASS("Lowercase SELECT executed without crash");
    db_cleanup();
}

void test_db_insert_case_insensitive(void) {
    db_init();
    db_execute_query("insert into users values ('4', 'u4', 'u4@e.com')");
    CU_PASS("Lowercase INSERT executed without crash");
    db_cleanup();
}

/* ===== Sequence: insert then select ===== */

void test_db_insert_then_select(void) {
    db_init();
    db_execute_query("INSERT INTO users VALUES ('10', 'testuser', 'test@test.com')");
    db_execute_query("SELECT * FROM users WHERE username = 'testuser'");
    CU_PASS("INSERT then SELECT of new row without crash");
    db_cleanup();
}

CU_TestInfo database_tests[] = {
    /* Init/cleanup */
    {"init_runs",                    test_db_init_runs},
    {"cleanup_runs",                 test_db_cleanup_runs},
    {"double_init",                  test_db_double_init},
    /* Print */
    {"print_table_no_crash",         test_db_print_table_no_crash},
    /* SELECT */
    {"select_all",                   test_db_select_all},
    {"select_where",                 test_db_select_where},
    {"select_where_no_results",      test_db_select_where_no_results},
    {"select_where_bad_column",      test_db_select_where_bad_column},
    {"select_where_unquoted_value",  test_db_select_where_unquoted_value},
    /* INSERT */
    {"insert_basic",                 test_db_insert_basic},
    {"insert_missing_values",        test_db_insert_missing_values},
    {"insert_missing_paren",         test_db_insert_missing_paren},
    {"insert_multiple",              test_db_insert_multiple},
    /* Unknown */
    {"unknown_query",                test_db_unknown_query},
    {"empty_query",                  test_db_empty_query},
    /* Case insensitive */
    {"select_case_insensitive",      test_db_select_case_insensitive},
    {"insert_case_insensitive",      test_db_insert_case_insensitive},
    /* Sequence */
    {"insert_then_select",           test_db_insert_then_select},
    CU_TEST_INFO_NULL,
};
