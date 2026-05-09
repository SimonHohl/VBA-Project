#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <CUnit/Basic.h>

#include "../src/input.h"
#include "../src/database.h"
#include "../src/detector.h"

/* --- Pomocné makrá pre lepšiu čitateľnosť úrovní hrozieb --- */
#define SAFE      0
#define WARNING   1
#define DANGEROUS 2

/* =========================================================
 * 1. INPUT TESTS (input.c)
 * ========================================================= */

void test_input_read_line(void) {
    const char *test_file = "test_stdin.txt";
    FILE *fp = fopen(test_file, "w");
    if (!fp) return;
    fputs("unit test line\n", fp);
    fclose(fp);

    /* Presmerovanie stdin */
    if (freopen(test_file, "r", stdin)) {
        char buffer[256];
        char *res = input_read_line(buffer, sizeof(buffer));

        CU_ASSERT_PTR_NOT_NULL(res);
        CU_ASSERT_STRING_EQUAL(buffer, "unit test line");

        /* Obnovenie stdin (Windows: CON, Linux: /dev/tty) */
        #ifdef _WIN32
            freopen("CON", "r", stdin);
        #else
            freopen("/dev/tty", "r", stdin);
        #endif
    }
    remove(test_file);
}

void test_input_null_buffer(void) {
    char *res = input_read_line(NULL, 256);
    CU_ASSERT_PTR_NULL(res);
}

void test_input_sanitize(void) {
    char dst[256];

    input_sanitize("SELECT * FROM users", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT * FROM users");

    input_sanitize("SELECT * -- comment", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT *");

    input_sanitize("SELECT /* hidden */ *", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT  *");

    input_sanitize("admin' #", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "admin'");

    input_sanitize("SELECT *; DROP TABLE", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT * DROP TABLE");
}

/* =========================================================
 * 2. DATABASE TESTS (database.c)
 * ========================================================= */

void test_db_lifecycle(void) {
    db_init();
    /* Po inicializacii ma tabulka 3 seedovane riadky */
    CU_ASSERT_EQUAL(db_row_count(), 3);
    CU_ASSERT_STRING_EQUAL(db_get_field(0, 1), "admin");
    CU_ASSERT_STRING_EQUAL(db_get_field(1, 1), "user1");
    CU_ASSERT_STRING_EQUAL(db_get_field(2, 1), "user2");

    db_cleanup();
    /* Po cleanup je tabulka prazdna */
    CU_ASSERT_EQUAL(db_row_count(), 0);
}

void test_db_queries(void) {
    db_init();
    int initial_rows = db_row_count();
    CU_ASSERT_EQUAL(initial_rows, 3);

    /* SELECT - read-only operacie nesmia menit pocet riadkov */
    db_execute_query("SELECT *");
    db_execute_query("SELECT * WHERE id = 1");
    db_execute_query("SELECT * WHERE username = 'admin'");
    db_execute_query("SELECT * WHERE fake_col = 'error'");
    CU_ASSERT_EQUAL(db_row_count(), initial_rows);

    /* Validny INSERT - prida prave jeden riadok s ocakavanymi hodnotami */
    db_execute_query("INSERT INTO users VALUES ('10', 'new_user', 'new@mail.com')");
    CU_ASSERT_EQUAL(db_row_count(), initial_rows + 1);
    CU_ASSERT_STRING_EQUAL(db_get_field(initial_rows, 0), "10");
    CU_ASSERT_STRING_EQUAL(db_get_field(initial_rows, 1), "new_user");
    CU_ASSERT_STRING_EQUAL(db_get_field(initial_rows, 2), "new@mail.com");

    /* Nevalidny INSERT (chyba zatvorka) - tabulka sa nesmie zmenit */
    int rows_before_invalid = db_row_count();
    db_execute_query("INSERT INTO users VALUES 'invalid_format'");
    CU_ASSERT_EQUAL(db_row_count(), rows_before_invalid);

    /* Nepodporovany prikaz DELETE - tabulka sa nesmie zmenit */
    db_execute_query("DELETE FROM users WHERE id=1");
    CU_ASSERT_EQUAL(db_row_count(), rows_before_invalid);

    db_cleanup();
}

/* =========================================================
 * 3. DETECTOR TESTS (detector.c)
 * ========================================================= */

void test_detector_analyze(void) {
    /* Testovanie bezpečných dopytov */
    CU_ASSERT_EQUAL(detector_analyze("SELECT * FROM users"), SAFE);

    /* Testovanie WARNING úrovne (1) */
    CU_ASSERT_EQUAL(detector_analyze("SELECT * FROM users WHERE name = 'a' OR "), WARNING);
    CU_ASSERT_EQUAL(detector_analyze("1'; UPDATE users SET admin=1"), WARNING);

    /* Testovanie DANGEROUS úrovne (2) */
    CU_ASSERT_EQUAL(detector_analyze("SELECT * FROM users WHERE name = '' OR 1=1"), DANGEROUS);
    CU_ASSERT_EQUAL(detector_analyze("SELECT *; DROP TABLE users"), DANGEROUS);
    CU_ASSERT_EQUAL(detector_analyze(" uNiON sELecT"), DANGEROUS);
}

void test_empty_input(void) {
    /* Test na uplne prazdny retazec*/
    const char *empty_query = "";
    CU_ASSERT_EQUAL(detector_analyze(empty_query), SAFE);
}

void test_buffer_overflow_protection(void) {
    /* Test na extremne dlhy vstup (3000 znakov)*/
    char massive_query[3000];
    memset(massive_query, 'A', sizeof(massive_query) - 1);
    massive_query[sizeof(massive_query) - 1] = '\0';

    CU_ASSERT_EQUAL(detector_analyze(massive_query), SAFE);
}

/* =========================================================
 * HLAVNÝ SPÚŠŤAČ
 * ========================================================= */

int main(void) {
    if (CUE_SUCCESS != CU_initialize_registry()) {
        return CU_get_error();
    }

    /* Registrácia sád (Suites) */
    CU_pSuite suite_input = CU_add_suite("Input_Suite", NULL, NULL);
    CU_pSuite suite_db    = CU_add_suite("Database_Suite", NULL, NULL);
    CU_pSuite suite_det   = CU_add_suite("Detector_Suite", NULL, NULL);

    if (suite_input && suite_db && suite_det) {
        /* Pridanie testov pre Input */
        CU_add_test(suite_input, "Test: Input Sanitization", test_input_sanitize);
        CU_add_test(suite_input, "Test: Stdin Mocking", test_input_read_line);
        CU_add_test(suite_input, "Test: NULL Buffer Handling", test_input_null_buffer);

        /* Pridanie testov pre Database */
        CU_add_test(suite_db, "Test: DB Creation", test_db_lifecycle);
        CU_add_test(suite_db, "Test: DB Queries", test_db_queries);

        /* Pridanie testov pre Detector */
        CU_add_test(suite_det, "Test: SQL Injection Detection", test_detector_analyze);
                CU_add_test(suite_det, "Test: Empty Input Handling", test_empty_input);
                CU_add_test(suite_det, "Test: Buffer Overflow Protection", test_buffer_overflow_protection);
    }

    /* Spustenie a výstup */
    CU_basic_set_mode(CU_BRM_NORMAL);
    CU_basic_run_tests();

    unsigned int failed = CU_get_number_of_tests_failed();
    CU_cleanup_registry();

    return (failed > 0) ? 1 : 0;
}
