#include <stdio.h>
#include <stdlib.h>
#include "Shape.h"
#include "Circle.h"
#include "Sphere.h"

/*
 * Test: DCAST / CxOOP_DCAST / CxOOP_UPCAST.
 * Upcasts (derived* -> ancestor*) are checked at compile time; the argument
 * is evaluated once; NULL stays NULL; usable in a static initializer.
 * Casts that are not upcasts must fail to compile: see compile_fail/.
 */

/* Usable in a static initializer */
static Sphere g_sphere;
static Shape *g_shape = DCAST(Shape, &g_sphere);

int main(void)
{
    int pass = 1;

    /* Test 1: the argument is evaluated exactly once */
    Sphere arr[3] = {{0}};
    Sphere *it = arr;
    Shape *first = DCAST(Shape, it++);
    if (it != arr + 1 || (void*)first != (void*)&arr[0]) {
        printf("FAIL: DCAST evaluated its argument %d times\n", (int)(it - arr)); pass = 0;
    } else {
        printf("PASS: DCAST evaluates its argument once\n");
    }

    /* Test 2: the three spellings are the same cast */
    Sphere sp = {0};
    CONSTRUCTOR_Sphere(&sp);
    if ((void*)CxOOP_UPCAST(Circle, &sp) != (void*)&sp ||
        (void*)CxOOP_DCAST(Circle, &sp)  != (void*)&sp ||
        (void*)DCAST(Circle, &sp)        != (void*)&sp) {
        printf("FAIL: UPCAST/DCAST disagree\n"); pass = 0;
    } else {
        printf("PASS: CxOOP_UPCAST, CxOOP_DCAST and DCAST agree\n");
    }

    /* Test 3: casting to the object's own class is allowed */
    if ((void*)DCAST(Sphere, &sp) != (void*)&sp) {
        printf("FAIL: DCAST to own class\n"); pass = 0;
    } else {
        printf("PASS: DCAST to own class\n");
    }

    /* Test 4: NULL stays NULL */
    Sphere *none = NULL;
    if (CxOOP_UPCAST(Shape, none) != NULL) {
        printf("FAIL: UPCAST(NULL) not NULL\n"); pass = 0;
    } else {
        printf("PASS: UPCAST(NULL) is NULL\n");
    }

    /* Test 5: static initializer */
    if ((void*)g_shape != (void*)&g_sphere) {
        printf("FAIL: DCAST in static initializer\n"); pass = 0;
    } else {
        printf("PASS: DCAST works in a static initializer\n");
    }

    sp.Destroy(&sp);

    if (!pass) { printf("\nSOME TESTS FAILED\n"); return EXIT_FAILURE; }
    printf("\nALL TESTS PASSED\n");
    return EXIT_SUCCESS;
}
