// One binary for the 3DS host tests: each test file reports its failure count.
#include <stdio.h>

int test_session_run(void);
int test_save3ds_run(void);
int test_dash_run(void);

int main(void) {
    int failures = test_session_run() + test_save3ds_run() + test_dash_run();
    if (failures) { printf("%d FAILED\n", failures); return 1; }
    printf("all tests passed\n");
    return 0;
}
