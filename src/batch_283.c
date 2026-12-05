#include "batch.h"

void sub_8007192C(uint32 object)
{
    uint32 instance, owner, resource;
    FUNCTION_MARKER(0x8007192C, "LEVEL.BIN");
    instance = r_u32(object + 0x100);
    if (instance) {
        sub_8006B234(instance, object, 2);
        owner = r_u32(object + 0x304);
        resource = r_u32(owner + 0x3C);
        if (resource)
            sub_80036E44(resource);
    } else {
        owner = r_u32(object + 0x304);
        resource = r_u32(owner + 0x3C);
        if (resource) {
            sub_8006B234(resource, 0, 2);
            owner = r_u32(object + 0x304);
            resource = r_u32(owner + 0x3C);
            sub_80036E44(resource);
        }
    }
    sub_8006A318(object);
}
