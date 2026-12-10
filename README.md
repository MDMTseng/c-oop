# CxOOP - Lightweight OOP for C

Single-header macro library (~125 lines) that brings classes, inheritance, polymorphism, and encapsulation to plain C. No runtime library and no hidden allocation: methods are function pointers stored in each object.

Requires C11 (it uses anonymous structs), or GCC/Clang in any `-std` mode.

## Features

- **Encapsulation** - public and private members/methods per class
- **Single inheritance** - unlimited depth: a child's DNA macro names its parent's DNA
- **Polymorphism** - virtual method dispatch through function pointers
- **Method override with SUPER access** - call the parent implementation via `SUPER_methodName`
- **Type-checked methods** - an implementation or override whose signature differs from the declaration is reported as incompatible pointer types (an error by default in GCC 14+ and Clang 16+, or with `-Werror`)
- **Compile-time-checked upcast** - `DCAST(Ancestor, ptr)` turns a derived pointer into an ancestor pointer; any other cast fails to compile
- **Virtual destructor** - `Destroy()` always calls the most-derived destructor
- **Heap helpers** - `CxOOP_ALLOC` / `CxOOP_DELETE` for heap-allocated objects
- **Stack-friendly** - objects can live on the stack with zero-init + constructor

## Quick Start

```bash
make            # build example
./bin/example   # run

make test       # run all tests, the must-not-compile checks, then the
                # tests again with the ISO C fallback (-DCxOOP_PORTABLE)

make -C test run CC=clang
make -C test run EXTRA_CFLAGS="-fsanitize=address,undefined"
```

Expected output:

```
==== Stack Allocation & Constructors ====
Shape  name=Shape
Circle name=Circle  radius=5.0
Sphere name=Sphere  radius=3.0

==== Polymorphism (area + describe) ====
  area = 0.0000  ->  [Shape] name=Shape area=0.00
  area = 78.5398  ->  [Shape] name=Circle area=78.54
  area = 113.0973  ->  [Sphere] name=Sphere surface_area=113.10

==== Upcast (DCAST) ====
Sphere -> Circle upcast OK, radius=3.0
Sphere -> Shape  upcast OK, name=Sphere
Shape  -> Circle is not an upcast: rejected at compile time
...
```

## Defining a Class (Root)

Every class needs a header with seven macros and a `CxOOP_OBJECT_DECLARE` call.

**Shape.h**

```c
#ifndef SHAPE_H_
#define SHAPE_H_

#include "CxOOP.h"

/* Root class: DNA_ macro is empty */
#define Shape_DNA_(X,COBJ)

/* Public members — accessible from any pointer to Shape */
#define Shape_PUBLIC_MEMBER_            const char* name;

/* Private members — only accessible via __OMNI__Shape inside the .c file */
#define Shape_PRIVATE_MEMBER_           int _id;

/* Public methods — virtual, dispatched through function pointers */
#define Shape_PUBLIC_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, area, COBJ* self) \
        MACRO_X(COBJ, int, describe, COBJ* self)

/* Private methods — stored in the hidden private space */
#define Shape_PRIVATE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, int, getID, COBJ* self)

/* Override methods — empty for root class */
#define Shape_OVERRIDE_METHOD_(COBJ,MACRO_X)

CxOOP_OBJECT_DECLARE(Shape)
int CONSTRUCTOR_Shape(Shape* obj);

#endif
```

**Shape.c**

```c
#include "Shape.h"
#include <stdio.h>

CxOOP_DECLARE_METHOD(Shape)

int CONSTRUCTOR_Shape(Shape* obj)
{
    CxOOP_INIT_METHOD(Shape, obj);
    obj->name = "Shape";
    return 0;
}

int DESTRUCTOR_Shape(Shape* obj)
{
    (void)obj;
    return 0;
}

static double area(Shape* self)
{
    (void)self;
    return 0.0;
}

static int describe(Shape* self)
{
    printf("[Shape] name=%s area=%.2f\n", self->name, self->area(self));
    return 0;
}

static int getID(Shape* self)
{
    __OMNI__Shape *oself = CxOOP_OMNI(Shape, self);
    return oself->_id;
}
```

## Inheriting a Class

In the DNA macro, expand the parent's DNA and then `X(Parent,COBJ)`. List overridden methods in `OVERRIDE_METHOD_`; their signatures must match the parent's, with `COBJ* self`.

**Circle.h**

```c
#ifndef CIRCLE_H_
#define CIRCLE_H_

#include "CxOOP.h"
#include "Shape.h"

/* Inherit from Shape: Shape's DNA, then Shape itself */
#define Circle_DNA_(X,COBJ)             Shape_DNA_(X,COBJ) X(Shape,COBJ)

#define Circle_PUBLIC_MEMBER_           double radius;
#define Circle_PRIVATE_MEMBER_

#define Circle_PUBLIC_METHOD_(COBJ,MACRO_X)
#define Circle_PRIVATE_METHOD_(COBJ,MACRO_X)

/* Override Shape's area() */
#define Circle_OVERRIDE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, area, COBJ* self)

CxOOP_OBJECT_DECLARE(Circle)
int CONSTRUCTOR_Circle(Circle* obj);

#endif
```

**Circle.c**

```c
#include "Circle.h"

CxOOP_DECLARE_METHOD(Circle)

int CONSTRUCTOR_Circle(Circle* obj)
{
    CONSTRUCTOR_Shape(DCAST(Shape, obj));   /* call parent constructor */
    CxOOP_INIT_METHOD(Circle, obj);         /* wire up Circle's methods */
    obj->radius = 0.0;
    obj->name = "Circle";
    return 0;
}

int DESTRUCTOR_Circle(Circle* obj)
{
    DESTRUCTOR_Shape(DCAST(Shape, obj));    /* chain to parent destructor */
    return 0;
}

static double area(Circle* self)
{
    return 3.14159265 * self->radius * self->radius;
}
```

## Multi-Level Inheritance and SUPER Access

Each level names its own parent the same way; there is no depth limit. Use `SUPER_methodName` to call the parent version.

**Sphere.h** (extends Circle)

```c
#define Sphere_DNA_(X,COBJ)             Circle_DNA_(X,COBJ) X(Circle,COBJ)

#define Sphere_OVERRIDE_METHOD_(COBJ,MACRO_X) \
        MACRO_X(COBJ, double, area, COBJ* self) \
        MACRO_X(COBJ, int, describe, COBJ* self)
```

**Sphere.c**

```c
static double area(Sphere* self)
{
    __OMNI__Sphere *oself = CxOOP_OMNI(Sphere, self);
    double circle_area = oself->SUPER_area((void*)oself);
    return 4.0 * circle_area;   /* surface area = 4 * pi * r^2 */
}
```

## Using Objects

### Stack allocation

```c
Circle c = {0};
CONSTRUCTOR_Circle(&c);
c.radius = 5.0;
printf("area = %.2f\n", c.area(&c));
```

### Heap allocation

```c
Circle *c = CxOOP_ALLOC(Circle);
CONSTRUCTOR_Circle(c);
c->radius = 5.0;
printf("area = %.2f\n", c->area(c));
CxOOP_DELETE(c);
```

### Polymorphism

```c
Shape *arr[] = { &s, DCAST(Shape, &c), DCAST(Shape, &sp) };
for (int i = 0; i < 3; i++)
    arr[i]->describe(arr[i]);   /* dispatches to correct override */
```

### Upcast

```c
Circle *cc = DCAST(Circle, sphere_ptr);  /* Sphere* -> Circle* */
Circle *bad = DCAST(Circle, shape_ptr);  /* compile error: Circle is not an ancestor of Shape */
```

`DCAST` (also spelled `CxOOP_DCAST` / `CxOOP_UPCAST`) only converts to the object's own class or an ancestor, and the check happens at compile time. It evaluates its argument once, returns `NULL` for a `NULL` argument, costs nothing at runtime, and works in static initializers. There is no runtime type information, so there is no checked downcast from a base pointer to a derived one.

### Virtual destructor

```c
Shape *p = DCAST(Shape, &sphere);
p->Destroy(p);   /* calls Sphere -> Circle -> Shape destructors */
```

## API Reference

| Macro | Purpose |
|-------|---------|
| `CxOOP_OBJECT_DECLARE(CLASS)` | Generate struct types and destructor prototype |
| `CxOOP_DECLARE_METHOD(CLASS)` | Forward-declare all static method implementations |
| `CxOOP_INIT_METHOD(CLASS, ptr)` | Wire function pointers in constructor |
| `CxOOP_ALLOC(CLASS)` | Heap-allocate a zero-initialized object |
| `CxOOP_DELETE(ptr)` | Destroy + free a heap object |
| `CxOOP_UPCAST(Ancestor, ptr)` | Upcast, checked at compile time (`NULL` stays `NULL`) |
| `DCAST` / `CxOOP_DCAST` | Same as `CxOOP_UPCAST` |
| `CxOOP_OMNI(CLASS, ptr)` | Cast to `__OMNI__` view (access private + SUPER) |
| `CxOOP_EXTENDS_` / `2_` / `3_` | Deprecated; see below |

## Deprecated: the CxOOP_EXTENDS helpers

Earlier versions wrote the DNA macro as `CxOOP_EXTENDS_(Parent,X,COBJ)`, with variants `EXTENDS2_` and `EXTENDS3_`. They still work, but they expand the parent's DNA inside a shared macro, and the C preprocessor never re-expands a macro inside its own expansion. So each variant can appear only once in a whole inheritance chain, not just "differently from the parent", and a chain can be at most three levels below the root.

To migrate, change one line per class:

```c
/* before */  #define Sphere_DNA_(X,COBJ)  CxOOP_EXTENDS2_(Circle,X,COBJ)
/* after  */  #define Sphere_DNA_(X,COBJ)  Circle_DNA_(X,COBJ) X(Circle,COBJ)
```

Inserting a class in the middle of a chain always means changing the child that now inherits from it: its DNA macro, and the parent constructor and destructor it calls.

## Compiler support

- C11, or GCC/Clang in any `-std` mode (C99 included). Classes whose private section is empty (no private members, private methods or overrides) cost nothing on GCC/Clang.
- Other compilers (e.g. MSVC), or any compiler with `-DCxOOP_PORTABLE`: a one-byte placeholder keeps empty private sections valid ISO C. `make test` runs the suite in this mode too.

## Limitations

- **Per-object method table** - every object stores all of its method pointers, including one `SUPER_` pointer per override, so objects are larger than their data (`sizeof(Sphere)` is 80 bytes, 56 of them function pointers).
- **No runtime type information** - there is no checked downcast.
- **Function pointer types** - an inherited method is called through a pointer typed for the caller's class, e.g. Circle's `area(Circle*)` through Shape's `double (*)(Shape*)`. This works on all mainstream ABIs, but ISO C leaves it undefined, and Clang's `-fsanitize=function` and CFI (`-fsanitize=cfi-icall`) report it.

## License

MIT License. See [LICENSE](LICENSE) for details.
