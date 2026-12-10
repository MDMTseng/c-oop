/* EXPECT: no member named.*___Circle_priv_space */
/* Shape -> Circle is a downcast, not an upcast: it must not compile. */
#include "Shape.h"
#include "Circle.h"

Circle *to_circle(Shape *s) { return DCAST(Circle, s); }
