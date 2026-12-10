#include <stdio.h>
#include <stdlib.h>
#include "CxOOP.h"

/*
 * Test: classes with no private members, private methods or overrides.
 *
 * Their private struct is empty, which ISO C does not allow. On GCC/Clang the
 * library accepts it at no cost; elsewhere (or with -DCxOOP_PORTABLE) it adds
 * a one-byte placeholder. Either way this file compiles under
 * -pedantic -Werror. The test makefile builds it in both modes.
 */

/* --- Plain: root, public member and method only --- */
#define Plain_DNA_(X,COBJ)
#define Plain_PUBLIC_MEMBER_            int x;
#define Plain_PRIVATE_MEMBER_
#define Plain_PUBLIC_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, int, getX, COBJ* self)
#define Plain_PRIVATE_METHOD_(COBJ,MACRO_X)
#define Plain_OVERRIDE_METHOD_(COBJ,MACRO_X)
CxOOP_OBJECT_DECLARE(Plain)

/* --- Bare: child with a public member only --- */
#define Bare_DNA_(X,COBJ)               Plain_DNA_(X,COBJ) X(Plain,COBJ)
#define Bare_PUBLIC_MEMBER_             int y;
#define Bare_PRIVATE_MEMBER_
#define Bare_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Bare_PRIVATE_METHOD_(COBJ,MACRO_X)
#define Bare_OVERRIDE_METHOD_(COBJ,MACRO_X)
CxOOP_OBJECT_DECLARE(Bare)

#if defined(__GNUC__) && !defined(CxOOP_PORTABLE)
_Static_assert(sizeof(struct _PRIVATE_SPACE_Plain) == 0, "empty private section should cost nothing on GCC/Clang");
#endif

CxOOP_DECLARE_METHOD(Plain)

int CONSTRUCTOR_Plain(Plain* obj) { CxOOP_INIT_METHOD(Plain, obj); obj->x = 1; return 0; }
int DESTRUCTOR_Plain(Plain* obj)  { obj->x = -1; return 0; }
static int getX(Plain* self)      { return self->x; }

int CONSTRUCTOR_Bare(Bare* obj)
{
    CONSTRUCTOR_Plain(DCAST(Plain, obj));
    CxOOP_INIT_METHOD(Bare, obj);
    obj->y = 2;
    return 0;
}
int DESTRUCTOR_Bare(Bare* obj) { return DESTRUCTOR_Plain(DCAST(Plain, obj)); }

int main(void)
{
    int pass = 1;

    Bare b = {0};
    CONSTRUCTOR_Bare(&b);
    b.x = 10;

    Plain *p = DCAST(Plain, &b);
    if (p->getX(p) != 10 || b.y != 2) {
        printf("FAIL: empty-private class members/methods wrong\n"); pass = 0;
    } else {
        printf("PASS: classes with empty private sections work\n");
    }

    p->Destroy(p);
    if (b.x != -1) {
        printf("FAIL: virtual Destroy did not reach Plain's destructor\n"); pass = 0;
    } else {
        printf("PASS: virtual Destroy through empty-private chain\n");
    }

    printf("info: sizeof(Plain)=%d sizeof(Bare)=%d\n", (int)sizeof(Plain), (int)sizeof(Bare));

    if (!pass) { printf("\nSOME TESTS FAILED\n"); return EXIT_FAILURE; }
    printf("\nALL TESTS PASSED\n");
    return EXIT_SUCCESS;
}
