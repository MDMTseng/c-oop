#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Shape.h"
#include "Circle.h"
#include "Sphere.h"

/*
 * Test: inheritance deeper than the deprecated CxOOP_EXTENDS helpers allow.
 *
 * Shape -> Circle -> Sphere -> Ball -> Football -> SignedFootball
 *
 * Each child's DNA names its parent's DNA directly, so the chain can grow
 * without a depth limit. With the helpers, this chain could not compile: each
 * helper variant may appear only once in a whole chain.
 */

static char dtor_log[16];
static void log_dtor(const char *tag) { strncat(dtor_log, tag, sizeof(dtor_log) - strlen(dtor_log) - 1); }

/* --- Ball (depth 3): adds a member, a private member and a method --- */
#define Ball_DNA_(X,COBJ)               Sphere_DNA_(X,COBJ) X(Sphere,COBJ)
#define Ball_PUBLIC_MEMBER_             double bounce;
#define Ball_PRIVATE_MEMBER_            int _pressure;
#define Ball_PUBLIC_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, bounciness, COBJ* self)
#define Ball_PRIVATE_METHOD_(COBJ,MACRO_X)
#define Ball_OVERRIDE_METHOD_(COBJ,MACRO_X)
CxOOP_OBJECT_DECLARE(Ball)

/* --- Football (depth 4): overrides area(), skipping Ball, which does not --- */
#define Football_DNA_(X,COBJ)           Ball_DNA_(X,COBJ) X(Ball,COBJ)
#define Football_PUBLIC_MEMBER_         int panels;
#define Football_PRIVATE_MEMBER_
#define Football_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Football_PRIVATE_METHOD_(COBJ,MACRO_X)
#define Football_OVERRIDE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, area, COBJ* self)
CxOOP_OBJECT_DECLARE(Football)

/* --- SignedFootball (depth 5): members only --- */
#define SignedFootball_DNA_(X,COBJ)     Football_DNA_(X,COBJ) X(Football,COBJ)
#define SignedFootball_PUBLIC_MEMBER_   const char* signer;
#define SignedFootball_PRIVATE_MEMBER_  int _serial;
#define SignedFootball_PUBLIC_METHOD_(COBJ,MACRO_X)
#define SignedFootball_PRIVATE_METHOD_(COBJ,MACRO_X)
#define SignedFootball_OVERRIDE_METHOD_(COBJ,MACRO_X)
CxOOP_OBJECT_DECLARE(SignedFootball)

/* --- Ball implementation --- */
CxOOP_DECLARE_METHOD(Ball)

int CONSTRUCTOR_Ball(Ball* obj)
{
    CONSTRUCTOR_Sphere(DCAST(Sphere, obj));
    CxOOP_INIT_METHOD(Ball, obj);
    obj->name = "Ball";
    obj->bounce = 0.5;
    CxOOP_OMNI(Ball, obj)->_pressure = 2;
    return 0;
}

int DESTRUCTOR_Ball(Ball* obj)
{
    log_dtor("B");
    return DESTRUCTOR_Sphere(DCAST(Sphere, obj));
}

static double bounciness(Ball* self)
{
    return self->bounce * CxOOP_OMNI(Ball, self)->_pressure;
}

/* --- Football implementation --- */
CxOOP_DECLARE_METHOD(Football)

int CONSTRUCTOR_Football(Football* obj)
{
    CONSTRUCTOR_Ball(DCAST(Ball, obj));
    CxOOP_INIT_METHOD(Football, obj);
    obj->name = "Football";
    obj->panels = 32;
    return 0;
}

int DESTRUCTOR_Football(Football* obj)
{
    log_dtor("F");
    return DESTRUCTOR_Ball(DCAST(Ball, obj));
}

static double area(Football* self)
{
    __OMNI__Football *oself = CxOOP_OMNI(Football, self);
    return 2.0 * oself->SUPER_area(self);    /* SUPER is Sphere's area */
}

/* --- SignedFootball implementation --- */
int CONSTRUCTOR_SignedFootball(SignedFootball* obj)
{
    CONSTRUCTOR_Football(DCAST(Football, obj));
    CxOOP_INIT_METHOD(SignedFootball, obj);
    obj->name = "SignedFootball";
    obj->signer = "nobody";
    CxOOP_OMNI(SignedFootball, obj)->_serial = 7;
    return 0;
}

int DESTRUCTOR_SignedFootball(SignedFootball* obj)
{
    log_dtor("S");
    return DESTRUCTOR_Football(DCAST(Football, obj));
}

static int near(double a, double b) { return a > b - 0.001 && a < b + 0.001; }

int main(void)
{
    int pass = 1;
    const double pi = 3.14159265;

    SignedFootball s = {0};
    CONSTRUCTOR_SignedFootball(&s);
    s.radius = 1.0;
    s.signer = "Pele";

    /* Test 1: members of every level are reachable directly */
    if (strcmp(s.name, "SignedFootball") != 0 || s.radius != 1.0 || s.bounce != 0.5 ||
        s.panels != 32 || strcmp(s.signer, "Pele") != 0) {
        printf("FAIL: members across 6 levels not reachable\n"); pass = 0;
    } else {
        printf("PASS: members across 6 levels reachable directly\n");
    }

    /* Test 2: upcast to every ancestor */
    if ((void*)DCAST(Football, &s) != (void*)&s || (void*)DCAST(Ball, &s) != (void*)&s ||
        (void*)DCAST(Sphere, &s)   != (void*)&s || (void*)DCAST(Circle, &s) != (void*)&s ||
        (void*)DCAST(Shape, &s)    != (void*)&s) {
        printf("FAIL: upcast to an ancestor changed the address\n"); pass = 0;
    } else {
        printf("PASS: upcast to all 5 ancestors\n");
    }

    /* Test 3: an override at depth 4 dispatches through the root, and its
       SUPER skips Ball (no override) and reaches Sphere */
    Shape *as_shape = DCAST(Shape, &s);
    double got = as_shape->area(as_shape);
    if (!near(got, 2.0 * 4.0 * pi)) {
        printf("FAIL: area via Shape* got %.4f, expected %.4f\n", got, 8.0 * pi); pass = 0;
    } else {
        printf("PASS: depth-4 override with SUPER reaches Sphere's area\n");
    }

    /* Test 4: a method introduced at depth 3 works from depth 5 and via Ball* */
    Ball *as_ball = DCAST(Ball, &s);
    if (!near(s.bounciness(&s), 1.0) || !near(as_ball->bounciness(as_ball), 1.0)) {
        printf("FAIL: inherited bounciness() wrong\n"); pass = 0;
    } else {
        printf("PASS: depth-3 method callable from depth 5\n");
    }

    /* Test 5: the virtual destructor runs the whole chain, most derived first */
    dtor_log[0] = '\0';
    as_shape->Destroy(as_shape);
    if (strcmp(dtor_log, "SFB") != 0) {
        printf("FAIL: destructor order \"%s\", expected \"SFB\"\n", dtor_log); pass = 0;
    } else {
        printf("PASS: virtual Destroy runs SignedFootball -> Football -> Ball -> ...\n");
    }

    /* Test 6: heap object through the root pointer */
    SignedFootball *hs = CxOOP_ALLOC(SignedFootball);
    CONSTRUCTOR_SignedFootball(hs);
    hs->radius = 2.0;
    Shape *hp = DCAST(Shape, hs);
    if (!near(hp->area(hp), 2.0 * 4.0 * pi * 4.0)) {
        printf("FAIL: heap area via Shape* wrong\n"); pass = 0;
    } else {
        printf("PASS: heap object at depth 5 dispatches correctly\n");
    }
    dtor_log[0] = '\0';
    CxOOP_DELETE(hp);
    if (strcmp(dtor_log, "SFB") != 0) {
        printf("FAIL: CxOOP_DELETE destructor order \"%s\"\n", dtor_log); pass = 0;
    } else {
        printf("PASS: CxOOP_DELETE through Shape* runs the whole chain\n");
    }

    if (!pass) { printf("\nSOME TESTS FAILED\n"); return EXIT_FAILURE; }
    printf("\nALL TESTS PASSED\n");
    return EXIT_SUCCESS;
}
