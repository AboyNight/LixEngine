#include <cstdio>

extern int runMathTests();
extern int runSceneTests();

int main() {
    int failures = 0;
    failures += runMathTests();
    failures += runSceneTests();
    if (failures == 0) {
        std::printf("TOUS LES TESTS PASSENT\n");
        return 0;
    }
    std::printf("%d TEST(S) EN ECHEC\n", failures);
    return 1;
}
