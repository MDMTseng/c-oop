/* EXPECT: incompatible */
/* An override whose parameters differ from Shape's area(Shape* self).
   Before the fix this compiled silently and returned garbage at runtime. */
#include "Shape.h"

#define Bad_DNA_(X,COBJ)                Shape_DNA_(X,COBJ) X(Shape,COBJ)
#define Bad_PUBLIC_MEMBER_
#define Bad_PRIVATE_MEMBER_
#define Bad_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Bad_PRIVATE_METHOD_(COBJ,MACRO_X)
#define Bad_OVERRIDE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, area, COBJ* self, int extra)
CxOOP_OBJECT_DECLARE(Bad)
CxOOP_DECLARE_METHOD(Bad)

int CONSTRUCTOR_Bad(Bad* obj) { CONSTRUCTOR_Shape(DCAST(Shape, obj)); CxOOP_INIT_METHOD(Bad, obj); return 0; }
int DESTRUCTOR_Bad(Bad* obj)  { return DESTRUCTOR_Shape(DCAST(Shape, obj)); }
static double area(Bad* self, int extra) { (void)self; return extra; }
