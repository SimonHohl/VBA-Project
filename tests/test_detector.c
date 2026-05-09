#include <CUnit/CUnit.h>
#include "../src/detector.h"

/* ===== SAFE queries ===== */

void test_detector_safe_plain_select(void) {
    CU_ASSERT_EQUAL(detector_analyze("SELECT * FROM users"), THREAT_SAFE);
}

void test_detector_safe_select_where(void) {
    CU_ASSERT_EQUAL(detector_analyze("SELECT id FROM users WHERE name = 'alice'"), THREAT_SAFE);
}

void test_detector_safe_insert(void) {
    CU_ASSERT_EQUAL(detector_analyze("INSERT INTO users VALUES ('4', 'bob', 'bob@example.com')"), THREAT_SAFE);
}

void test_detector_safe_empty_string(void) {
    CU_ASSERT_EQUAL(detector_analyze(""), THREAT_SAFE);
}

void test_detector_safe_normal_text(void) {
    CU_ASSERT_EQUAL(detector_analyze("hello world"), THREAT_SAFE);
}

/* ===== Tautology attacks ===== */

void test_detector_tautology_or_1_eq_1(void) {
    CU_ASSERT_EQUAL(detector_analyze("' OR 1=1 --"), THREAT_DANGEROUS);
}

void test_detector_tautology_or_str_eq(void) {
    CU_ASSERT_EQUAL(detector_analyze("' OR '1'='1"), THREAT_DANGEROUS);
}

void test_detector_tautology_or_a_eq_a(void) {
    CU_ASSERT_EQUAL(detector_analyze("' OR 'a'='a"), THREAT_DANGEROUS);
}

void test_detector_tautology_or_true(void) {
    CU_ASSERT_EQUAL(detector_analyze("' OR TRUE"), THREAT_DANGEROUS);
}

void test_detector_tautology_with_parens(void) {
    CU_ASSERT_EQUAL(detector_analyze("') OR ('1'='1"), THREAT_DANGEROUS);
}

/* ===== Comment-based injection ===== */

void test_detector_comment_double_dash(void) {
    CU_ASSERT_EQUAL(detector_analyze("admin' --"), THREAT_DANGEROUS);
}

void test_detector_comment_hash(void) {
    CU_ASSERT_EQUAL(detector_analyze("admin' #"), THREAT_DANGEROUS);
}

void test_detector_comment_block(void) {
    CU_ASSERT_EQUAL(detector_analyze("admin'/*comment*/"), THREAT_DANGEROUS);
}

/* ===== Union-based injection ===== */

void test_detector_union_select(void) {
    CU_ASSERT_EQUAL(detector_analyze("' UNION SELECT * FROM passwords --"), THREAT_DANGEROUS);
}

void test_detector_union_all_select(void) {
    CU_ASSERT_EQUAL(detector_analyze("' UNION ALL SELECT * FROM passwords --"), THREAT_DANGEROUS);
}

/* ===== Stacked queries ===== */

void test_detector_drop_table(void) {
    CU_ASSERT_EQUAL(detector_analyze("; DROP TABLE users"), THREAT_DANGEROUS);
}

void test_detector_delete(void) {
    CU_ASSERT_EQUAL(detector_analyze("; DELETE FROM users"), THREAT_DANGEROUS);
}

void test_detector_stacked_insert(void) {
    int level = detector_analyze("; INSERT INTO users VALUES ('hack')");
    CU_ASSERT(level >= THREAT_WARNING);
}

void test_detector_stacked_update(void) {
    int level = detector_analyze("; UPDATE users SET admin=1");
    CU_ASSERT(level >= THREAT_WARNING);
}

/* ===== Suspicious patterns (WARNING level) ===== */

void test_detector_suspicious_or(void) {
    int level = detector_analyze("admin' OR username='x'");
    CU_ASSERT(level >= THREAT_WARNING);
}

void test_detector_suspicious_and(void) {
    int level = detector_analyze("admin' AND 1=1");
    CU_ASSERT(level >= THREAT_WARNING);
}

void test_detector_suspicious_semicolon(void) {
    int level = detector_analyze("admin' ;");
    CU_ASSERT(level >= THREAT_WARNING);
}

void test_detector_exec_call(void) {
    int level = detector_analyze("EXEC(xp_cmdshell)");
    CU_ASSERT(level >= THREAT_WARNING);
}

void test_detector_execute_call(void) {
    int level = detector_analyze("EXECUTE(sp_who)");
    CU_ASSERT(level >= THREAT_WARNING);
}

/* ===== Case insensitivity ===== */

void test_detector_case_insensitive_union(void) {
    CU_ASSERT_EQUAL(detector_analyze("' union select * from passwords"), THREAT_DANGEROUS);
}

void test_detector_case_insensitive_drop(void) {
    CU_ASSERT_EQUAL(detector_analyze("; drop TABLE users"), THREAT_DANGEROUS);
}

void test_detector_case_insensitive_or_true(void) {
    CU_ASSERT_EQUAL(detector_analyze("' or true"), THREAT_DANGEROUS);
}

/* ===== Combined / complex attacks ===== */

void test_detector_combined_tautology_and_comment(void) {
    CU_ASSERT_EQUAL(detector_analyze("' OR 1=1 --"), THREAT_DANGEROUS);
}

void test_detector_combined_union_and_drop(void) {
    CU_ASSERT_EQUAL(detector_analyze("' UNION SELECT * FROM users; DROP TABLE users --"), THREAT_DANGEROUS);
}

/* ===== Max threat level logic ===== */

void test_detector_max_threat_dangerous_over_warning(void) {
    /* Contains both WARNING (' OR ) and DANGEROUS (' OR 1=1) patterns */
    int level = detector_analyze("' OR 1=1");
    CU_ASSERT_EQUAL(level, THREAT_DANGEROUS);
}

CU_TestInfo detector_tests[] = {
    /* Safe */
    {"safe_plain_select",               test_detector_safe_plain_select},
    {"safe_select_where",               test_detector_safe_select_where},
    {"safe_insert",                     test_detector_safe_insert},
    {"safe_empty_string",               test_detector_safe_empty_string},
    {"safe_normal_text",                test_detector_safe_normal_text},
    /* Tautology */
    {"tautology_or_1_eq_1",            test_detector_tautology_or_1_eq_1},
    {"tautology_or_str_eq",            test_detector_tautology_or_str_eq},
    {"tautology_or_a_eq_a",            test_detector_tautology_or_a_eq_a},
    {"tautology_or_true",              test_detector_tautology_or_true},
    {"tautology_with_parens",          test_detector_tautology_with_parens},
    /* Comment-based */
    {"comment_double_dash",            test_detector_comment_double_dash},
    {"comment_hash",                   test_detector_comment_hash},
    {"comment_block",                  test_detector_comment_block},
    /* Union-based */
    {"union_select",                   test_detector_union_select},
    {"union_all_select",               test_detector_union_all_select},
    /* Stacked queries */
    {"drop_table",                     test_detector_drop_table},
    {"delete",                         test_detector_delete},
    {"stacked_insert",                 test_detector_stacked_insert},
    {"stacked_update",                 test_detector_stacked_update},
    /* Suspicious patterns */
    {"suspicious_or",                  test_detector_suspicious_or},
    {"suspicious_and",                 test_detector_suspicious_and},
    {"suspicious_semicolon",           test_detector_suspicious_semicolon},
    {"exec_call",                      test_detector_exec_call},
    {"execute_call",                   test_detector_execute_call},
    /* Case insensitivity */
    {"case_insensitive_union",         test_detector_case_insensitive_union},
    {"case_insensitive_drop",          test_detector_case_insensitive_drop},
    {"case_insensitive_or_true",       test_detector_case_insensitive_or_true},
    /* Combined */
    {"combined_tautology_and_comment", test_detector_combined_tautology_and_comment},
    {"combined_union_and_drop",        test_detector_combined_union_and_drop},
    /* Threat level logic */
    {"max_threat_dangerous_over_warning", test_detector_max_threat_dangerous_over_warning},
    CU_TEST_INFO_NULL,
};
