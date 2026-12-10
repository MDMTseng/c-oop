#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "CxOOP.h"

/*
 * Test: the public view and the __OMNI__ view agree on where each private
 * section lives, even when the public members end on an offset that is not
 * aligned for the private members.
 *
 * Before the fix, the public view stored the private section as a char array
 * (alignment 1) while __OMNI__ laid the private members out with their own
 * alignment. Here Base's private section sat at offset 12 in one view and 16
 * in the other, so Base writing its private `secret` overwrote Kid's public
 * `kid_value`.
 *
 * The bug only shows when a public section ends with data: public methods are
 * laid out after the public members, and as pointers they realign the section.
 * So these classes have private methods only, and the private accessors below
 * stand in for code in the class's own .c file.
 */

/* --- Base: public ends on a 4-byte boundary, private needs 8 --- */
#define Base_DNA_(X,COBJ)
#define Base_PUBLIC_MEMBER_             int count;
#define Base_PRIVATE_MEMBER_            double secret;
#define Base_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Base_PRIVATE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, getSecret, COBJ* self)
#define Base_OVERRIDE_METHOD_(COBJ,MACRO_X)
CxOOP_OBJECT_DECLARE(Base)

/* --- Kid: same pattern one level down, with a 1-byte public member --- */
#define Kid_DNA_(X,COBJ)                Base_DNA_(X,COBJ) X(Base,COBJ)
#define Kid_PUBLIC_MEMBER_              int kid_value; char flag;
#define Kid_PRIVATE_MEMBER_             long long kid_secret;
#define Kid_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Kid_PRIVATE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, long long, getKidSecret, COBJ* self)
#define Kid_OVERRIDE_METHOD_(COBJ,MACRO_X)
CxOOP_OBJECT_DECLARE(Kid)

/* Each private member is at the same place in both views. Measured from the
 * start of the private section, so this holds with or without CxOOP_PORTABLE's
 * placeholder member. */
_Static_assert(offsetof(__OMNI__Base, secret) - offsetof(Base, ___Base_priv_space)
               == offsetof(struct _PRIVATE_SPACE_Base, secret),
               "Base: private section offset differs between views");
_Static_assert(offsetof(__OMNI__Kid, kid_secret) - offsetof(Kid, ___Kid_priv_space)
               == offsetof(struct _PRIVATE_SPACE_Kid, kid_secret),
               "Kid: private section offset differs between views");
_Static_assert(offsetof(__OMNI__Kid, ___Base_priv_space) == offsetof(Kid, ___Base_priv_space),
               "Kid: inherited private section offset differs between views");
_Static_assert(offsetof(__OMNI__Kid, kid_value) == offsetof(Kid, kid_value),
               "Kid: public member offset differs between views");
_Static_assert(sizeof(Base) == sizeof(__OMNI__Base), "Base: views differ in size");
_Static_assert(sizeof(Kid) == sizeof(__OMNI__Kid), "Kid: views differ in size");

/* --- Base implementation --- */
CxOOP_DECLARE_METHOD(Base)

int CONSTRUCTOR_Base(Base* obj)
{
    CxOOP_INIT_METHOD(Base, obj);
    obj->count = 0;
    CxOOP_OMNI(Base, obj)->secret = 0.0;
    return 0;
}

int DESTRUCTOR_Base(Base* obj) { (void)obj; return 0; }

static double getSecret(Base* self) { return CxOOP_OMNI(Base, self)->secret; }

/* Private access, as Base.c would do it */
static void base_set_secret(Base* self, double v) { CxOOP_OMNI(Base, self)->secret = v; }
static double base_get_secret(Base* self)         { return CxOOP_OMNI(Base, self)->getSecret(self); }

/* --- Kid implementation --- */
CxOOP_DECLARE_METHOD(Kid)

int CONSTRUCTOR_Kid(Kid* obj)
{
    CONSTRUCTOR_Base(DCAST(Base, obj));
    CxOOP_INIT_METHOD(Kid, obj);
    obj->kid_value = 0;
    obj->flag = 0;
    CxOOP_OMNI(Kid, obj)->kid_secret = 0;
    return 0;
}

int DESTRUCTOR_Kid(Kid* obj) { return DESTRUCTOR_Base(DCAST(Base, obj)); }

static long long getKidSecret(Kid* self) { return CxOOP_OMNI(Kid, self)->kid_secret; }

/* Private access, as Kid.c would do it */
static void kid_set_secret(Kid* self, long long v) { CxOOP_OMNI(Kid, self)->kid_secret = v; }
static long long kid_get_secret(Kid* self)         { return CxOOP_OMNI(Kid, self)->getKidSecret(self); }

int main(void)
{
    int pass = 1;

    /* Test 1: a parent's private write does not touch the child's public members */
    Kid k = {0};
    CONSTRUCTOR_Kid(&k);
    k.count = 7;
    k.kid_value = 1234;
    k.flag = 'x';

    Base *b = DCAST(Base, &k);
    base_set_secret(b, 3.5);

    if (k.kid_value != 1234 || k.flag != 'x' || k.count != 7) {
        printf("FAIL: Base private write corrupted public members (count=%d kid_value=%d flag=%d)\n",
               k.count, k.kid_value, k.flag);
        pass = 0;
    } else {
        printf("PASS: Base private write leaves public members intact\n");
    }

    if (base_get_secret(b) != 3.5) {
        printf("FAIL: Base private value read back as %f\n", base_get_secret(b));
        pass = 0;
    } else {
        printf("PASS: Base private value reads back\n");
    }

    /* Test 2: the child's private write does not touch anything else */
    kid_set_secret(&k, 0x0102030405060708LL);
    if (k.kid_value != 1234 || k.flag != 'x' || k.count != 7 || base_get_secret(b) != 3.5) {
        printf("FAIL: Kid private write corrupted other members\n");
        pass = 0;
    } else {
        printf("PASS: Kid private write leaves other members intact\n");
    }
    if (kid_get_secret(&k) != 0x0102030405060708LL) {
        printf("FAIL: Kid private value lost\n");
        pass = 0;
    } else {
        printf("PASS: Kid private value reads back\n");
    }

    /* Test 3: a heap object of exactly sizeof(Kid) is big enough for the
       private writes (run under -fsanitize=address to catch overflows) */
    Kid *hk = CxOOP_ALLOC(Kid);
    CONSTRUCTOR_Kid(hk);
    kid_set_secret(hk, 42);
    base_set_secret(DCAST(Base, hk), 1.25);
    if (base_get_secret(DCAST(Base, hk)) != 1.25 || kid_get_secret(hk) != 42) {
        printf("FAIL: heap Kid private value lost\n");
        pass = 0;
    } else {
        printf("PASS: heap Kid private writes stay inside the object\n");
    }
    CxOOP_DELETE(hk);

    k.Destroy(&k);

    if (!pass) { printf("\nSOME TESTS FAILED\n"); return EXIT_FAILURE; }
    printf("\nALL TESTS PASSED\n");
    return EXIT_SUCCESS;
}
