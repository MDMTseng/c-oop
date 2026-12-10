#ifndef C_X_OOP_H_
#define C_X_OOP_H_

/* CxOOP needs C11 (anonymous structs), or GCC/Clang in any -std mode. */

#include <stdlib.h>

/* A class may have no private members, private methods or overrides.
 * ISO C forbids an empty struct, so:
 *  - GCC/Clang: allow it (size 0, no cost) and keep -pedantic quiet with __extension__.
 *  - Other compilers, or -DCxOOP_PORTABLE: add a one-byte placeholder member. */
#if defined(__GNUC__) && !defined(CxOOP_PORTABLE)
#  define CxOOP_EXT_ __extension__
#  define CxOOP__PRIV_PLACEHOLDER_(CLASSNAME)
#else
#  define CxOOP_EXT_
#  define CxOOP__PRIV_PLACEHOLDER_(CLASSNAME) char ___##CLASSNAME##_reserved;
#endif

#define CxOOP__METHOD__DECLARE(PREFIX,RET,FUNCNAME,...)\
        static RET FUNCNAME ( __VA_ARGS__ );
#define CxOOP__METHOD__SPAN(PREFIX,RET,FUNCNAME,...)\
        RET (* FUNCNAME )( __VA_ARGS__ );
#define CxOOP__METHOD__OVERRIDE_SPAN(PREFIX,RET,FUNCNAME,...)\
        RET (* SUPER_##FUNCNAME )( __VA_ARGS__ );

#define CxOOP_STRUCT_PUB_(CLASSNAME,COBJ)\
        CLASSNAME##_PUBLIC_MEMBER_\
        CLASSNAME##_PUBLIC_METHOD_(COBJ,CxOOP__METHOD__SPAN)\

#define CxOOP_STRUCT_PRIV_(CLASSNAME,COBJ)\
        CxOOP__PRIV_PLACEHOLDER_(CLASSNAME)\
        CLASSNAME##_PRIVATE_MEMBER_\
        CLASSNAME##_PRIVATE_METHOD_(COBJ,CxOOP__METHOD__SPAN)\
        CLASSNAME##_OVERRIDE_METHOD_(COBJ,CxOOP__METHOD__OVERRIDE_SPAN)\

/* Public view: a class's private section is one opaque member of its real
 * struct type, so it has the same alignment, offset and size as in the
 * __OMNI__ view below. */
#define CxOOP_STRUCT_OBJ_(CLASSNAME,COBJ)\
        CxOOP_STRUCT_PUB_(CLASSNAME,COBJ)\
        CxOOP_EXT_ struct _PRIVATE_SPACE_##CLASSNAME ___##CLASSNAME##_priv_space;\

/* __OMNI__ view: the same layout, with the private section as an anonymous
 * struct so its members are reached directly (oself->_id). */
#define CxOOP_STRUCT___OMNI__OBJ_(CLASSNAME,COBJ)\
        CxOOP_STRUCT_PUB_(CLASSNAME,COBJ)\
        CxOOP_EXT_ struct { CxOOP_STRUCT_PRIV_(CLASSNAME,COBJ) };

#define CxOOP_OBJECT_DECLARE(CLASSNAME) \
        typedef struct _##CLASSNAME CLASSNAME;\
        typedef struct ___OMNI__##CLASSNAME __OMNI__##CLASSNAME;\
        CxOOP_EXT_ struct _PRIVATE_SPACE_##CLASSNAME\
        {\
            CxOOP_STRUCT_PRIV_(CLASSNAME,CLASSNAME)\
        };\
        struct ___OMNI__##CLASSNAME/* A struct to access all members, use it carefully */\
        {\
            int (*Destroy)(CLASSNAME* self);\
            CLASSNAME##_DNA_(CxOOP_STRUCT_OBJ_,CLASSNAME)\
            CxOOP_STRUCT___OMNI__OBJ_(CLASSNAME,CLASSNAME)\
        };\
        struct _##CLASSNAME/* A struct to provide encapsulation */\
        {\
            int (*Destroy)(CLASSNAME* self);\
            CLASSNAME##_DNA_(CxOOP_STRUCT_OBJ_,CLASSNAME)\
            CxOOP_STRUCT_OBJ_(CLASSNAME,CLASSNAME)\
        };\
        int DESTRUCTOR_##CLASSNAME( CLASSNAME * obj);

#define CxOOP_DECLARE_METHOD(CLASSNAME) \
        CLASSNAME##_PUBLIC_METHOD_(CLASSNAME,CxOOP__METHOD__DECLARE)\
        CLASSNAME##_PRIVATE_METHOD_(CLASSNAME,CxOOP__METHOD__DECLARE)\
        CLASSNAME##_OVERRIDE_METHOD_(CLASSNAME,CxOOP__METHOD__DECLARE)\

/* Plain typed assignments: if an implementation or an override does not
 * match the declared signature, the compiler reports incompatible pointer
 * types instead of the call silently going wrong at runtime. */
#define CxOOP__METHOD__SETTING(PREFIX,RET,FUNCNAME,...)\
        omni_obj_____->FUNCNAME = FUNCNAME;\

#define CxOOP__METHOD__OVERRIDE_SETTING(PREFIX,RET,FUNCNAME,...)\
        omni_obj_____->SUPER_##FUNCNAME = omni_obj_____->FUNCNAME;\
        omni_obj_____->FUNCNAME = FUNCNAME;\

#define CxOOP_INIT_METHOD(CLASSNAME,obj_ptr)\
        __OMNI__##CLASSNAME *omni_obj_____ = (__OMNI__##CLASSNAME*)(void*)(obj_ptr);\
        omni_obj_____->Destroy = DESTRUCTOR_##CLASSNAME;\
        CLASSNAME##_PUBLIC_METHOD_(CLASSNAME,CxOOP__METHOD__SETTING)\
        CLASSNAME##_PRIVATE_METHOD_(CLASSNAME,CxOOP__METHOD__SETTING)\
        CLASSNAME##_OVERRIDE_METHOD_(CLASSNAME,CxOOP__METHOD__OVERRIDE_SETTING)\

/* Inheritance: a child's DNA macro names its parent's DNA directly:
 *
 *     #define Circle_DNA_(X,COBJ)   Shape_DNA_(X,COBJ) X(Shape,COBJ)
 *     #define Sphere_DNA_(X,COBJ)   Circle_DNA_(X,COBJ) X(Circle,COBJ)
 *
 * Each level is a differently named macro, so there is no depth limit.
 *
 * Deprecated, kept for existing code: the CxOOP_EXTENDS helpers expand the
 * parent's DNA inside a shared macro, and the preprocessor never re-expands a
 * macro inside its own expansion. Each variant can therefore appear only once
 * in a whole inheritance chain, which caps the depth at three levels. */
#define CxOOP_EXTENDS_(PARENT,X,COBJ)  PARENT##_DNA_(X,COBJ) X(PARENT,COBJ)
#define CxOOP_EXTENDS2_(PARENT,X,COBJ) PARENT##_DNA_(X,COBJ) X(PARENT,COBJ)
#define CxOOP_EXTENDS3_(PARENT,X,COBJ) PARENT##_DNA_(X,COBJ) X(PARENT,COBJ)

/* Heap allocation */
#define CxOOP_ALLOC(CLASS)  ((CLASS*)calloc(1, sizeof(CLASS)))
#define CxOOP_DELETE(ptr)   do { if(ptr){ (ptr)->Destroy(ptr); free(ptr); } } while(0)

/* Upcast: derived* -> ancestor* (or the same class).
 * Checked at compile time only: it does not compile unless toCLASS is the
 * class of obj_PTR or one of its ancestors. obj_PTR is evaluated once, NULL
 * stays NULL, and there is no runtime cost; it can be used in a static
 * initializer. There is no runtime type information, so a base -> derived
 * downcast cannot be checked and is not provided. */
#define CxOOP_UPCAST(toCLASS,obj_PTR) \
        (1 ? (toCLASS*)(void*)(obj_PTR) \
           : (toCLASS*)(0*sizeof((obj_PTR)->___##toCLASS##_priv_space)))
#define CxOOP_DCAST(toCLASS,obj_PTR)  CxOOP_UPCAST(toCLASS,obj_PTR)
#define DCAST(toCLASS,obj_PTR)        CxOOP_UPCAST(toCLASS,obj_PTR)

#define CxOOP_OMNI(CLASSNAME,obj_ptr) ((__OMNI__##CLASSNAME*)((CLASSNAME*)(obj_ptr)))

#endif  //C_X_OOP_H_
