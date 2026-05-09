#include <CUnit/CUnit.h>
#include <CUnit/Basic.h>
#include <stdio.h>

/* Test arrays defined in individual test files */
extern CU_TestInfo detector_tests[];
extern CU_TestInfo input_tests[];
extern CU_TestInfo database_tests[];

/* Suite definitions */
static CU_SuiteInfo suites[] = {
    {"Detector Tests",  NULL, NULL, NULL, NULL, detector_tests},
    {"Input Tests",     NULL, NULL, NULL, NULL, input_tests},
    {"Database Tests",  NULL, NULL, NULL, NULL, database_tests},
    CU_SUITE_INFO_NULL,
};

int main(void) {
    if (CU_initialize_registry() != CUE_SUCCESS) {
        fprintf(stderr, "Failed to initialize CUnit registry\n");
        return CU_get_error();
    }

    if (CU_register_suites(suites) != CUE_SUCCESS) {
        fprintf(stderr, "Failed to register test suites: %s\n",
                CU_get_error_msg());
        CU_cleanup_registry();
        return CU_get_error();
    }

    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();

    unsigned int failures = CU_get_number_of_failures();
    CU_cleanup_registry();

    return (failures > 0) ? 1 : 0;
}
