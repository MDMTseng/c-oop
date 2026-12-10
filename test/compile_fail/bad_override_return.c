/* EXPECT: incompatible */
/* An override whose return type differs from Shape's double area(). */
#include "Shape.h"

#define Bad_DNA_(X,COBJ)                Shape_DNA_(X,COBJ) X(Shape,COBJ)
#define Bad_PUBLIC_MEMBER_
#define Bad_PRIVATE_MEMBER_
#define Bad_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Bad_PRIVATE_METHOD_(COBJ,MACRO_X)
#define Bad_OVERRIDE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, int, area, COBJ* self)
CxOOP_OBJECT_DECLARE(Bad)
CxOOP_DECLARE_METHOD(Bad)

int CONSTRUCTOR_Bad(Bad* obj) { CONSTRUCTOR_Shape(DCAST(Shape, obj)); CxOOP_INIT_METHOD(Bad, obj); return 0; }
int DESTRUCTOR_Bad(Bad* obj)  { return DESTRUCTOR_Shape(DCAST(Shape, obj)); }
static int area(Bad* self) { (void)self; return 42; }
