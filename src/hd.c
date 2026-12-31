#include "hd.h"
#include "online.h"
#include "lan.h"
#include "level2p_body.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"
#include "vid.h"
#include "vid_shadow.h"
#include "vid_psx_sampling.h"
#include "diagnostics.h"
#include "triangles.h"

#include "actors.h"
#include "hud.h"
#include "animation.h"
#include "controls.h"
#include "callbacks.h"
#include "render.h"
#include "game_main.h"

typedef struct
{
    VECTORF eye;
    QUATF rotation;
    float projection, width_scale, far_depth;
} HD_POSE;

typedef struct
{
    HD_POSE previous, current;
    HD_CAMERA camera;
    uint32 owner, target, mode, look_player, mount;
    uint8 valid;
} HD_VIEW;

static HD_VIEW views[2];

void hd_reset_views(void)
{
    memset(views, 0, sizeof(views));
}

static VECTORF hd_position(const AXIS_VECTOR *point)
{
    return (VECTORF){point->x / 65536.0f, point->y / 65536.0f, point->z / 65536.0f};
}

static VECTORF hd_direction(const AXIS_VECTOR *point, const AXIS_VECTOR *eye)
{
    return (VECTORF){(sint32)(point->wrap.x - eye->wrap.x) / 65536.0f, (sint32)(point->wrap.y - eye->wrap.y) / 65536.0f, (sint32)(point->wrap.z - eye->wrap.z) / 65536.0f};
}

void hd_capture_camera(uint32 index, uint32 object, uint32 projection)
{
    if (index >= 2)
        return;
    HD_VIEW *view = &views[index];
    const ACTOR_SLOT *slot = registered_actor_slot(object);
    const ACTOR_CAMERA *tracking = &slot->camera;
    const AXIS_VECTOR *eye = tracking->mode & 0x1800 ? &tracking->eye : &slot->motion.pos;
    VECTORF forward = hd_direction(&tracking->focus, eye);
    VECTORF reference = hd_direction(&tracking->ahead, eye);
    VECTORF up, right;
    MATRIXF basis;
    HD_POSE pose;
    uint32 owner = actor_slot_handle(slot);

    view->look_player = !(tracking->mode & 0x1800) && (tracking->mode & 0x480) ? resolve_actor_handle(tracking->target_handle) : 0;
    uint32 mount = mounted_view(view->look_player, &basis);
    if (mount || modern_look(view->look_player, 0, &basis))
        pose.width_scale = 1.0f;
    else
    {
        /* first-person offsets rotate about the eye before integer GTE rounding */
        if (view->look_player)
        {
            MATRIXF yaw;
            VECTORF focus = hd_position(&tracking->focus_offset);
            VECTORF ahead = hd_position(&tracking->ahead_offset);
            IdentityMatrixf(&yaw);
            RotMatrixYf((float)(tracking->focus_yaw & 0xFFFFFFF) * (RAD12 / 65536.0f), &yaw);
            focus.vy = forward.vy;
            uint32 player = view->look_player;
            if (player && (registered_actor_slot(player)->flags & 1))
            {
                /* keep scripted focus smoothing and replace the rounded pitch contribution */
                float pitch = (sint32)registered_actor_slot(player)->player.sight.pitch * (RAD12 / 65536.0f);
                VECTORF goal = hd_position(&tracking->focus_target);
                float x = fabsf(goal.vx), z = fabsf(goal.vz);
                float distance = x + z - 0.5f * fminf(x, z);
                float height = (float)(sint32)tracking->focus_height - distance * tanf(pitch);
                if (fabsf(height - goal.vy) < 8.0f)
                    focus.vy += height - goal.vy;
            }
            ahead.vy = reference.vy;
            ApplyMatrixf(&yaw, &focus, &forward);
            ApplyMatrixf(&yaw, &ahead, &reference);
        }
        NormalizeVectorf(&forward, &forward);
        NormalizeVectorf(&reference, &reference);
        OuterProductf(&forward, &reference, &up);
        /* retain the original cross-product length outside the rigid orientation */
        pose.width_scale = NormalizeVectorf(&up, &up);
        if (pose.width_scale < 0.00001f)
        {
            view->valid = 0;
            return;
        }
        OuterProductf(&up, &forward, &right);
        basis = (MATRIXF){
            {{right.vx, right.vy, right.vz}, {up.vx, up.vy, up.vz}, {forward.vx, forward.vy, forward.vz}}
        };
    }
    MatrixQuatf(&basis, &pose.rotation);
    pose.eye = hd_position(mount ? &registered_actor_slot(mount)->motion.pos : eye);
    pose.projection = (float)projection;
    /* the projection uses doubled view depth, fog stays in original units */
    pose.far_depth = 2.0f * tracking->far_depth;
    VECTORF last = view->current.eye;
    uint32 cut = fabsf(last.vx - pose.eye.vx) > 1024 || fabsf(last.vy - pose.eye.vy) > 1024 || fabsf(last.vz - pose.eye.vz) > 1024;
    if (!cut && view->mount == mount && view->valid && view->owner == owner && view->target == tracking->target_handle && view->mode == tracking->mode)
        view->previous = view->current;
    else
        view->previous = pose;
    view->mount = mount;
    view->current = pose;
    view->owner = owner;
    view->target = tracking->target_handle;
    view->mode = tracking->mode;
    view->valid = 1;
}

static float hd_mix(float a, float b, float phase)
{
    return a + (b - a) * phase;
}

static void hd_interpolate_cameras(float phase)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        HD_VIEW *view = &views[i];
        if (!view->valid)
            continue;
        const HD_POSE *a = &view->previous, *b = &view->current;
        HD_CAMERA *camera = &view->camera;
        QUATF rotation;
        uint32 direct = !view->mount && view->look_player && modern_look(view->look_player, 1, &camera->view);
        if (!direct)
        {
            SlerpQuatf(&a->rotation, &b->rotation, phase, &rotation);
            QuatMatrixf(&rotation, &camera->view);
        }
        camera->eye.vx = hd_mix(a->eye.vx, b->eye.vx, phase);
        camera->eye.vy = hd_mix(a->eye.vy, b->eye.vy, phase);
        camera->eye.vz = hd_mix(a->eye.vz, b->eye.vz, phase);
        if (view->mount)
        {
            /* interpolate the pivot before applying the eye offset */
            const float *forward = camera->view.m[2], *up = camera->view.m[1];
            camera->eye.vx -= MOUNT_EYE_BACK * forward[0] + MOUNT_EYE_HEIGHT * up[0];
            camera->eye.vy -= MOUNT_EYE_BACK * forward[1] + MOUNT_EYE_HEIGHT * up[1];
            camera->eye.vz -= MOUNT_EYE_BACK * forward[2] + MOUNT_EYE_HEIGHT * up[2];
        }
        camera->projection = hd_mix(a->projection, b->projection, phase);
        camera->far_depth = b->far_depth;
        float scale = direct ? 1.0f : hd_mix(a->width_scale, b->width_scale, phase);
        /* original projection doubles all rows and additionally scales vertical by five eighths */
        for (uint32 row = 0; row < 3; ++row)
        {
            float *axis = camera->view.m[row];
            float gain = row == 2 ? 2.0f : row == 1 ? 1.25f * scale : 2.0f * scale;
            for (uint32 column = 0; column < 3; ++column)
            {
                axis[column] *= gain;
            }
            camera->view.t[row] = -(axis[0] * camera->eye.vx + axis[1] * camera->eye.vy + axis[2] * camera->eye.vz);
        }
    }
}

const HD_CAMERA *hd_camera(uint32 index)
{
    return index < 2 && views[index].valid ? &views[index].camera : NULL;
}

enum
{
    HD_SHADOW_SIZE = 1024,
    HD_SOLID = 0,
    HD_HALF,
    HD_ADD,
    HD_SUB,
    HD_QUARTER,
    HD_PASSES
};

typedef struct
{
    VID_SHADER *shader;
    VID_MATERIAL *pass[HD_PASSES];
} HD_PIPELINE;

enum
{
    FX_BILLBOARD = 1,
    FX_TRAIL,
    FX_STREAK,
    FX_DEBRIS,
    FX_SMOKE,
    FX_TRACER,
    FX_BATCH = (VID_UNIFORM_VECTORS - 10) / 2
};

typedef struct
{
    float a[4], b[4];
} FX_POSE;

typedef struct
{
    const void *owner;
    uint32 tick, kind, handle, orientation;
    FX_POSE previous, current;
} HD_FX;

typedef enum
{
    HD_BACKGROUND,
    HD_MARKS,
    HD_FOREGROUND
} HD_STAGE;

typedef struct
{
    HD_STAGE stage;
    uint32 first, count, pass, decal, effects, name;
    const HD_FX *fx[FX_BATCH];
    sint32 clip[4];
} HD_BATCH;

typedef struct
{
    VID_GEOMETRY *mesh;

    struct
    {
        const void *owner, *scene;
        uint32 tick;
        sint32 xy[4][2], delta[4][2];
    } motion[1024];

    HD_FX particles[2048];

    uint32 tick;
    HD_BATCH *batches;
    VID_VERTEX2D *vertices;
    uint32 capacity, used, count, batch_capacity;
    HD_STAGE stage;
    PSX_RECT area;
} HD_LAYER;

typedef struct
{
    VID_INDEX *indices;
    uint32 count[HD_PASSES], bits, mask;
    uint8 ready, gated;
} HD_SELECTION;

typedef struct
{
    VID_GEOMETRY *mesh;
    HD_SELECTION visible[2];
    uint32 id, dirty_first, dirty_end;
} HD_REGION;

typedef struct
{
    QUATF rotation;
    VECTORF position;
} HD_BONE;

typedef struct
{
    QUATF rotation;
    float scale[3], origin[3];
} HD_TRANSFORM;

typedef struct
{
    HD_TRANSFORM root;
    HD_BONE joints[MODEL_JOINT_LIMIT];
} HD_BODY_POSE;

typedef struct
{
    const SCENE_MATERIAL *material;
    VID_GEOMETRY *mesh;
    HD_TRANSFORM previous, current;
    uintptr start, end;
    uint32 owner, identity, count, frame;
    float tint;
    uint32 bone;
    VECTORF offset;
} HD_RIGID;

typedef struct
{
    HD_BODY_POSE previous, current;
    uint32 owner, frame, vertices, tint, groups, shadow_only, weapon;
    const MESH_POLYGONS *source;
    VID_GEOMETRY *mesh;
    uintptr start, end;
    HD_RIGID helmet;
} HD_BODY;

typedef struct
{
    const SCENE_MATERIAL *source;
    VID_TEXTURE *texture;
    VID_MATERIAL *pass;
    HD_BODY body;
    VID_GEOMETRY *weapon;
    uint32 kind, vertices;
    uint16 *atlas;
    VID_VERTEX16 *geometry, *gun;
    POLY_GT3 *packets;
    uint32 capacity;
} HD_PARTNER;

static HD_PARTNER partners[4];

typedef struct
{
    HD_RIGID props[1024];
    uint32 rigid[1024], prop_count;
    HD_BODY bodies[256];
    uint32 visible[256], count, frame;
} HD_ACTORS;

static struct
{
    HD_ACTORS actors[2];
    HD_BODY *fallen;
    uint32 fallen_count, fallen_capacity;
    MATRIX weapon_matrix;
    uint32 weapon_owner;
    float phase, brightness;
    HD_LAYER layer[2];
    HD_REGION regions[4];
    HD_PIPELINE ui, decal, world, body, shadow, sky;
    VID_GEOMETRY *stars;
    VID_TARGET *depth;
    MATRIXF light[2];
    VID_TEXTURE *vram;
    uint32 version, count, active, selected;
    uint32 regions_in_view[2], colors[2][40], color_count[2];
    uint32 *replay[2];
    DRAWENV replay_draw[2];
    float clear[3], flash, fog[2][4], point[2][2][4];
    uint8 uploaded, awaiting_scene;
} hd;

void hd_freeze_views(void)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        hd.layer[i].tick += 2;
        views[i].previous = views[i].current;
        HD_ACTORS *list = &hd.actors[i];
        for (uint32 j = 0; j < list->count; ++j)
        {
            HD_BODY *body = &list->bodies[list->visible[j]];
            body->previous = body->current;
        }
        for (uint32 j = 0; j < list->prop_count; ++j)
        {
            HD_RIGID *item = &list->props[list->rigid[j]];
            item->previous = item->current;
        }
    }
}

#define HD_SAMPLING \
    "uint vidPsxWord(ivec2 p){" \
    "uvec4 c=uvec4(floor(texelFetch(uTex,p,0)*vec4(31.,31.,31.,1.)+0.5));" \
    "return c.r|(c.g<<5)|(c.b<<10)|(c.a<<15);}\n" VID_PSX_SAMPLING_GLSL

#define HD_ATTR \
    "layout(location=0)in vec4 aPos;layout(location=1)in vec2 aUV;layout(location=2)in vec4 aColor;" \
    "layout(location=5)in uvec4 aTex;layout(location=6)in uvec2 aRect;" \
    "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;flat out uvec4 vTex;flat out uvec2 vRect;"

static const char star_vertex[] = "layout(location=0)in vec4 aPos;layout(location=1)in vec2 aUV;layout(location=2)in vec4 aColor;"
                                  "uniform vec4 uDraw[5];out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;"
                                  "void main(){vec3 q=vec3(dot(uDraw[0].xyz,aPos.xyz),dot(uDraw[1].xyz,aPos.xyz),dot(uDraw[2].xyz,aPos.xyz));"
                                  "float power=aPos.w;vec2 radius=uDraw[3].zw*(2.5+2.5*power);"
                                  "gl_Position=vec4(q.xy*uDraw[3].xy+aUV*radius*q.z,0.,q.z);"
                                  "float pulse=0.93+0.07*sin(uDraw[4].x*(1.1+power)+aPos.x*57.);"
                                  "vUV=aUV;vColor=vec4(aColor.rgb*(power*pulse*uDraw[4].y/255.),1.);vDepth=0.;vFog=vec2(0.);}";
static const char star_fragment[] = "void main(){float d=dot(vUV,vUV);float glow=exp(-5.*d)*0.13+exp(-32.*d);"
                                    "outColor=vec4(vColor.rgb*glow,1.);}";

static const char ui_vertex[] = HD_ATTR "layout(location=4)in float aAlpha;uniform vec4 uDraw[72];out vec2 vPixel;out vec3 vOffset;"
                                        "void main(){bool motion=(aTex.z&512u)!=0u;vPixel=aPos.xy+(motion?aPos.zw*uDraw[2].w:vec2(0.));"
                                        "if((aTex.z&32768u)!=0u){vec2 f=uDraw[5].zx;vec2 cs=length(f)>0.001?normalize(f):vec2(1.,0.);"
                                        "vec2 corner=sign(aUV.yx-vec2(127.5,159.5))*vec2(-1.,1.);"
                                        "vec2 rotated=mat2(cs.x,-cs.y,cs.y,cs.x)*corner;vPixel+=rotated*vec2(2.,1.)*(23.*400./521.);}"
                                        "vec2 p=(vPixel-uDraw[0].xy)/uDraw[0].zw;"
                                        "vec2 scale=!motion&&aPos.w>0.?vec2(1.):uDraw[2].xy;gl_Position=vec4((2.*p.x-1.)*scale.x+(1.-scale.x)*(motion?0.:aPos.z),(1.-2.*p.y)*scale.y,0.,1.);"
                                        "vOffset=vec3(0.);"
                                        "if((aTex.z&16384u)!=0u&&uDraw[7].x>0.){vec3 ray=vec3(gl_Position.xy/uDraw[6].xy,1.)*uDraw[9].xyz*uDraw[9].xyz;"
                                        "vOffset=ray.x*uDraw[3].xyz+ray.y*uDraw[4].xyz+ray.z*uDraw[5].xyz;}"
                                        "vUV=aUV;vColor=vec4(aColor.rgb,aAlpha);vTex=aTex;vRect=aRect;vDepth=0.;vFog=vec2(0.);}";

static const char decal_vertex[] = HD_ATTR "layout(location=4)in float aAlpha;uniform vec4 uDraw[72];out vec2 vPixel;out vec3 vOffset;"
                                           "vec3 viewPoint(vec3 p){vec4 v=vec4(p,1.);return vec3(dot(uDraw[3],v),dot(uDraw[4],v),dot(uDraw[5],v));}"
                                           "vec3 particle(){int i=10+2*int(aPos.z);vec4 a=uDraw[i],b=uDraw[i+1];vec3 q=viewPoint(a.xyz);"
                                           "if(aPos.w==1.){q.xy+=aPos.xy*vec2(a.w*dot(uDraw[3].xyz,uDraw[3].xyz),b.w*dot(uDraw[4].xyz,uDraw[4].xyz));}"
                                           "else if(aPos.w==2.){float size=a.w*(64.-4.*q.z/uDraw[7].x)/32.;q.xy+=aPos.xy*size*q.z/uDraw[7].x;}"
                                           "else if(aPos.w==3.||aPos.w==6.){vec3 t=viewPoint(b.xyz);if(max(q.z,t.z)<1.)return vec3(0.,0.,-1.);"
                                           "if(q.z<1.)q=mix(q,t,(1.-q.z)/(t.z-q.z));if(t.z<1.)t=mix(t,q,(1.-t.z)/(q.z-t.z));"
                                           "vec2 d=q.xy/q.z-t.xy/t.z;if(aPos.w==6.)d*=0.65/(max(length(d),0.000001)*uDraw[7].x);else d*=a.w;"
                                           "q=mix(q,t,aPos.y);q.xy+=vec2(d.y,-d.x)*aPos.x*q.z;}"
                                           "else if(aPos.w==5.){vec2 p=aPos.xy*b.xy;vec2 r=vec2(dot(p,vec2(b.z,-b.w)),dot(p,b.wz));"
                                           "q.xy+=r*vec2(dot(uDraw[3].xyz,uDraw[3].xyz),1.6*dot(uDraw[4].xyz,uDraw[4].xyz));}"
                                           "else{vec3 p=vec3(aPos.xy,0.);q=viewPoint(a.xyz+p+2.*cross(b.xyz,cross(b.xyz,p)+b.w*p));}return q;}"
                                           "void main(){bool fx=(aTex.z&2048u)!=0u;vec3 q=fx?particle():viewPoint(aPos.xyz);bool moon=(aTex.z&8192u)!=0u;"
                                           "if(moon)q=vec3(dot(uDraw[3].xyz,aPos.xyz),dot(uDraw[4].xyz,aPos.xyz),dot(uDraw[5].xyz,aPos.xyz));"
                                           "vOffset=moon?vec3(0.):q*uDraw[9].xyz;"
                                           "gl_Position=vec4(q.xy*uDraw[6].xy,q.z*uDraw[6].z+uDraw[6].w-(fx?0.:0.00002*q.z),q.z);if(moon){vec2 corner=2.*(aUV-vec2(aRect.x&255u,aRect.x>>8))/max(vec2(1.),vec2(aRect.y&255u,aRect.y>>8))-1.;"
                                           "gl_Position.xy+=corner*aPos.w*vec2(1.,0.625)*uDraw[6].xy;gl_Position.z=0.999999*q.z;}vPixel=uDraw[1].xy;"
                                           "vUV=aUV;vColor=vec4(aColor.rgb,aAlpha);vTex=aTex;vRect=aRect;vDepth=0.;vFog=vec2(0.);}";

static const char ui_fragment[] = HD_SAMPLING "uniform vec4 uDraw[72];in vec2 vPixel;in vec3 vOffset;flat in uvec4 vTex;flat in uvec2 vRect;"
                                              "void main(){if((vTex.z&1024u)==0u&&(any(lessThan(vPixel,uDraw[1].xy))||any(greaterThanEqual(vPixel,uDraw[1].zw))))discard;"
                                              "vec3 color=vColor.rgb/255.;"
                                              "if((vTex.z&16384u)!=0u&&uDraw[7].x>0.){float h=-normalize(vOffset).y;"
                                              "color=mix(vec3(uDraw[7].z),color,smoothstep(-0.82,0.82,h));}"
                                              "if((vTex.z&4u)!=0u){ivec2 m=ivec2(vRect.x&31u,vRect.x>>5)*8;"
                                              "ivec2 off=ivec2(vRect.y&31u,vRect.y>>5)*8;"
                                              "ivec2 p=(ivec2(floor(vUV))&~m)|(off&m);"
                                              "vec4 c;if((vTex.z&256u)!=0u){uint word;ivec4 region=ivec4(int(vRect.x&255u),int(vRect.x>>8),int(vRect.y&255u)+1,int(vRect.y>>8)+1);"
                                              "if((vTex.z&4096u)!=0u)c=vec4(vidPsxFilterAdditive(vUV+0.5-vec2(region.xy),vTex.x,vTex.y,region,0u,0u),1.);"
                                              "else c=vidPsxSample(vUV+0.5-vec2(region.xy),vTex.x,vTex.y,region,0u,vTex.w,true,false,word);}"
                                              "else c=vidPsxColor(vidPsxDecode(vTex.x,vTex.y,p&255),vTex.w,false);if(c.a==0.)discard;"
                                              "color=(vTex.z&1u)!=0u?c.rgb:c.rgb*vColor.rgb/128.;}"
                                              "color=clamp(color,0.,1.);if((vTex.z&1024u)!=0u){float f=clamp((length(vOffset)*2.-uDraw[8].w)/2048.,0.,1.);"
                                              "color=mix(color,uDraw[9].w>1.?vec3(0.):uDraw[8].rgb,f);}outColor=vec4(color*uDraw[2].z,vColor.a);}";

static const char body_vertex[] = HD_ATTR "uniform vec4 uDraw[72];out vec3 vDelta;"
                                          "void main(){int bone=8+2*int(aPos.w);vec4 r=uDraw[bone];"
                                          // tuck only the crown inside the equipped helmet
                                          "vec3 point=aPos.xyz;if(uDraw[7].z>0.&&aPos.w==uDraw[7].z)point.z-=max(point.z-17.,0.)*0.55;"
                                          "vec3 p=point+2.*cross(r.xyz,cross(r.xyz,point)+r.w*point)+uDraw[bone+1].xyz;"
                                          "vec4 v=vec4(p,1.);vec3 q=vec3(dot(uDraw[0],v),dot(uDraw[1],v),dot(uDraw[2],v));"
                                          "gl_Position=vec4(q.xy*uDraw[3].xy,q.z*uDraw[3].z+uDraw[3].w,q.z);"
                                          "if(uDraw[7].x>0.)gl_Position=vec4(q,1.);"
                                          "if(uDraw[7].y>0.)gl_Position.z=mix(-q.z,gl_Position.z,0.01);"
                                          "vDelta=q*uDraw[4].xyz;vUV=aUV+0.5;vColor=aColor*uDraw[4].w;"
                                          "vTex=aTex;vRect=aRect;vDepth=q.z;vFog=vec2(0.);}";

static const char world_vertex[] = HD_ATTR "uniform vec4 uDraw[72];out vec3 vDelta;"
                                           "void main(){vec4 p=vec4(aPos.xyz,1.);if(uDraw[56].x>0.)p.xyz=vec3(dot(uDraw[53],p),dot(uDraw[54],p),dot(uDraw[55],p));vec3 q=vec3(dot(uDraw[0],p),dot(uDraw[1],p),dot(uDraw[2],p));"
                                           "gl_Position=vec4(q.xy*uDraw[3].xy,q.z*uDraw[3].z+uDraw[3].w,q.z);"
                                           "vDelta=p.xyz-uDraw[4].xyz;vUV=aUV+0.5;vColor=aColor;"
                                           "if(aColor.a<40.&&uDraw[4].w>0.)vColor.rgb=uDraw[7+int(aColor.a)].rgb;"
                                           "if(uDraw[56].x>0.)vColor.rgb*=uDraw[56].y;vec3 d=p.xyz-uDraw[51].xyz;float attenuation=max(0.,1.-dot(d,d)*uDraw[51].w);"
                                           "vColor.rgb=min(vec3(255.),vColor.rgb+attenuation*uDraw[52].rgb);"
                                           "vTex=aTex;vRect=aRect;vDepth=q.z;vFog=vec2(0.);}";

static const char shadow_fragment[] = HD_SAMPLING "flat in uvec4 vTex;"
                                                  "void main(){if(vidPsxDecode(vTex.x,vTex.y,ivec2(floor(vUV))&255)==0u)discard;outColor=vec4(0.);}";

static const char world_fragment[] = HD_SAMPLING VID_SHADOW_SAMPLING_GLSL "uniform highp sampler2DArrayShadow uAux0;"
                                                                          "uniform vec4 uDraw[72];flat in uvec4 vTex;flat in uvec2 vRect;in vec3 vDelta;"
                                                                          "float visibility(){vec4 p=vec4(vDelta+uDraw[4].xyz,1.);"
                                                                          "vec3 q=vec3(dot(uDraw[47],p),dot(uDraw[48],p),dot(uDraw[49],p))*0.5+0.5;"
                                                                          "vec2 grad=vidShadowGradient(dFdx(q),dFdy(q));"
                                                                          "float texel=uDraw[50].y;vec2 edge=min(q.xy,1.-q.xy);float border=min(edge.x,edge.y);"
                                                                          "if(texel<=0.||border<2.*texel||q.z<0.||q.z>1.)return 1.;"
                                                                          "q.z-=uDraw[50].z;float lit=vidShadowTent3Array(uAux0,q,uDraw[50].x,vec2(texel),grad);"
                                                                          "return 1.-0.45*(1.-lit)*smoothstep(2.*texel,10.*texel,border);}"
                                                                          "void main(){float lit=uDraw[6].z>0.?visibility():1.;ivec4 region=ivec4(int(vRect.x&255u),int(vRect.x>>8),int(vRect.y&255u)+1,int(vRect.y>>8)+1);"
                                                                          "uint pass=uint(uDraw[6].x);uint word;"
                                                                          "vec4 c=vidPsxSample(vUV-vec2(region.xy),vTex.x,vTex.y,region,0u,pass!=0u?2u:vTex.z,true,false,word);"
                                                                          "if(c.a==0.)discard;vec3 color=clamp(c.rgb*vColor.rgb/128.,0.,1.);"
                                                                          "float distanceToEye=length(vDelta)*2.;float fog=clamp((distanceToEye-uDraw[5].w)/2048.,0.,1.);"
                                                                          "color=mix(color*lit,pass>1u?vec3(0.):uDraw[5].rgb,fog);outColor=vec4(color*uDraw[6].w,uDraw[6].y);}";

static float hd_alpha(uint32 pass)
{
    return pass == HD_HALF ? 0.5f : pass == HD_QUARTER ? 0.25f : 1.0f;
}

static void hd_pipeline(HD_PIPELINE *pipeline, const char *vertex, const char *fragment, uint32 depth)
{
    static const uint32 blends[] = {VID_BLEND_NONE, VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
    pipeline->shader = vid_shader_create(vertex, fragment);
    if (!pipeline->shader)
        runtime_error("HD shader creation failed", depth);
    for (uint32 i = 0; i < HD_PASSES; ++i)
    {
        VID_MATERIAL *material = vid_mat_create();
        if (!material)
            runtime_error("HD material allocation failed", i);
        VID_MATERIAL_DATA *data = vid_mat_data(material);
        data->texture = hd.vram;
        data->shader = pipeline->shader;
        data->blend = blends[i];
        data->depth_test = depth;
        data->depth_write = depth && !i && pipeline != &hd.decal;
        data->cull = pipeline == &hd.shadow || pipeline == &hd.decal ? 0 : depth;
        if (pipeline == &hd.world || pipeline == &hd.body)
            data->aux[0] = vid_target_texture(hd.depth);
        vid_mat_commit(material);
        pipeline->pass[i] = material;
    }
}

static void hd_release_pipeline(HD_PIPELINE *pipeline)
{
    if (!pipeline->shader)
        return;
    for (uint32 i = 0; i < HD_PASSES; ++i)
    {
        if (pipeline->pass[i])
            vid_mat_free(pipeline->pass[i]);
    }
    vid_shader_free(pipeline->shader);
}

void hd_forget_region(uint32 slot)
{
    HD_REGION *region = &hd.regions[slot];
    if (region->mesh)
        vid_mesh_free(region->mesh);
    for (uint32 i = 0; i < 2; ++i)
    {
        if (region->visible[i].indices)
            vid_index_free(region->visible[i].indices);
    }
    *region = (HD_REGION){0};
}

void hd_leave_scene(void)
{
    for (uint32 i = 0; i < 4; ++i)
    {
        HD_PARTNER *model = partners + i;
        if (model->weapon)
            vid_mesh_free(model->weapon);
        if (model->body.mesh)
            vid_mesh_free(model->body.mesh);
        if (model->pass)
            vid_mat_free(model->pass);
        if (model->texture)
            vid_tex_free(model->texture);
        gpu_packet_free(model->packets);
        free(model->atlas);
        free(model->geometry);
        free(model->gun);
        memset(model, 0, sizeof(*model));
    }
    for (uint32 i = 0; i < hd.fallen_count; ++i)
    {
        vid_mesh_free(hd.fallen[i].mesh);
        if (hd.fallen[i].helmet.mesh)
            vid_mesh_free(hd.fallen[i].helmet.mesh);
    }
    free(hd.fallen);
    hd.fallen = NULL;
    hd.fallen_count = hd.fallen_capacity = 0;
    if (hd.stars)
    {
        vid_mesh_free(hd.stars);
        hd.stars = NULL;
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        hd_forget_region(i);
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        HD_ACTORS *list = &hd.actors[i];
        for (uint32 j = 0; j < 256; ++j)
        {
            if (list->bodies[j].mesh)
                vid_mesh_free(list->bodies[j].mesh);
        }
        for (uint32 j = 0; j < 1024; ++j)
        {
            if (list->props[j].mesh)
                vid_mesh_free(list->props[j].mesh);
        }
        memset(list, 0, sizeof(*list));
    }
    hd_reset_views();
    hd.layer[0].tick += 2;
    hd.layer[1].tick += 2;
    hd.count = 0;
    hd.replay[0] = hd.replay[1] = NULL;
    hd.selected = 0;
    hd.awaiting_scene = 1;
    gpu_set_raster(1);
}

static void hd_free(void)
{
    hd_leave_scene();
    for (uint32 i = 0; i < 2; ++i)
    {
        if (hd.layer[i].mesh)
            vid_mesh_free(hd.layer[i].mesh);
        free(hd.layer[i].batches);
    }
    hd_release_pipeline(&hd.sky);
    hd_release_pipeline(&hd.ui);
    hd_release_pipeline(&hd.decal);
    hd_release_pipeline(&hd.body);
    hd_release_pipeline(&hd.world);
    hd_release_pipeline(&hd.shadow);
    if (hd.depth)
        vid_target_free(hd.depth);
    if (hd.vram)
        vid_tex_free(hd.vram);
    memset(&hd, 0, sizeof(hd));
}

static void hd_upload_pixels(VID_TEXTURE *texture, const uint16 *pixels)
{
    uint16 *out = (uint16 *)vid_tex_data(texture);
    for (uint32 i = 0; i < 1024 * 512; ++i)
    {
        uint16 w = pixels[i];
        out[i] = (uint16)((w & 31) << 11 | (w & 992) << 1 | (w & 31744) >> 9 | w >> 15);
    }
    vid_tex_commit(texture);
}

void hd_partner_assets(uint32 slot, const SCENE_MATERIAL *body, const uint8 *taf, uint32 size, const uint8 *textures, uint32 bytes)
{
    HD_PARTNER *model = partners + slot;
    // split-screen texture pages overlap the campaign map
    uint16 *atlas = calloc(1024 * 512, sizeof(uint16));
    if (!model->texture)
        model->texture = vid_tex_create_fmt(1024, 512, VID_RGBA5551);
    if (!atlas || !model->texture)
        runtime_error("Partner texture allocation failed", 0);
    decode_tim_sequence(textures, bytes, NULL, atlas);
    decode_tim_sequence(taf, size, NULL, atlas);
    hd_upload_pixels(model->texture, atlas);
    free(model->atlas);
    model->atlas = atlas;
    model->source = body;
}

static void hd_upload(void)
{
    if (!hd.vram)
    {
        xport_set_cleanup(hd_free);
        hd.vram = vid_tex_create_fmt(1024, 512, VID_RGBA5551);
        if (!hd.vram)
            runtime_error("HD texture allocation failed", 0);
        hd.depth = vid_target_create_depth_array(HD_SHADOW_SIZE, 2);
        if (!hd.depth)
            runtime_error("HD shadow target allocation failed", 0);
        hd_pipeline(&hd.shadow, body_vertex, shadow_fragment, 1);
        hd_pipeline(&hd.sky, star_vertex, star_fragment, 0);
        hd_pipeline(&hd.ui, ui_vertex, ui_fragment, 0);
        hd_pipeline(&hd.decal, decal_vertex, ui_fragment, 1);
        hd_pipeline(&hd.body, body_vertex, world_fragment, 1);
        hd_pipeline(&hd.world, world_vertex, world_fragment, 1);
    }
    uint32 version = gpu_vram_version();
    if (hd.uploaded && hd.version == version)
        return;
    hd_upload_pixels(hd.vram, VRAM);
    hd.uploaded = 1;
    hd.version = version;
}

void hd_interpolate_views(float phase)
{
    hd.phase = phase;
    hd_interpolate_cameras(phase);
}

void hd_face_changed(uint32 slot, uint32 index, uint32 changed_flags)
{
    HD_REGION *cache = &hd.regions[slot];
    if (!cache->mesh)
        return;
    if (!cache->dirty_end || index < cache->dirty_first)
        cache->dirty_first = index;
    if (index >= cache->dirty_end)
        cache->dirty_end = index + 1;
    if (changed_flags & 0x4060)
        cache->visible[0].ready = cache->visible[1].ready = 0;
}

static void hd_region_mesh(HD_REGION *cache, TSP_REGION *region, uint32 animated)
{
    uint32 first = cache->dirty_first, end = cache->dirty_end;
    if (!cache->mesh)
    {
        cache->mesh = vid_mesh_create_16(3 * region->face_count);
        if (!cache->mesh)
            runtime_error("HD terrain mesh allocation failed", region->face_count);
        first = 0;
        end = region->face_count;
    }
    VID_VERTEX16 *vertices = vid_mesh_data_16(cache->mesh);
    if (!vertices)
        runtime_error("HD terrain mesh update failed", cache->id);
    vertices += 3 * first;
    for (uint32 i = first; i < end; ++i)
    {
        const TSP_FACE *face = &region->faces[i];
        uint32 left = 255, top = 255, right = 0, bottom = 0;
        for (uint32 j = 0; j < 3; ++j)
        {
            uint32 u = face->uv[j] & 255, v = face->uv[j] >> 8;
            if (left > u)
                left = u;
            if (top > v)
                top = v;
            if (right < u)
                right = u;
            if (bottom < v)
                bottom = v;
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            const TSP_VERTEX *source = tsp_vertex(region, face->vertex[j]);
            VID_VERTEX16 *v = vertices++;
            *v = (VID_VERTEX16){0};
            v->pos[0] = (sint16)source->xy;
            v->pos[1] = (sint16)(source->xy >> 16);
            v->pos[2] = (sint16)source->z_pad;
            v->uv[0] = face->uv[j] & 255;
            v->uv[1] = face->uv[j] >> 8;
            for (uint32 k = 0; k < 3; ++k)
            {
                v->color[k] = (uint8)(source->color >> (k * 8));
            }
            v->color[3] = (source->color & 0xFF00FF) < 40 ? v->color[0] : 255;
            v->tex[0] = face->page_flags & 0xFFF;
            v->tex[1] = face->clut;
            v->tex[2] = (face->page_flags & 0x4000) != 0;
            v->rect[0] = (uint16)(left | top << 8);
            v->rect[1] = (uint16)((right - left) | (bottom - top) << 8);
        }
    }
    if (animated)
        vid_mesh_commit_range(cache->mesh, first * 3, (end - first) * 3);
    else
        vid_mesh_static(cache->mesh);
    cache->dirty_end = cache->dirty_first = 0;
}

static void hd_select_faces(HD_SELECTION *selection, TSP_REGION *region, uint32 bits, uint32 mask, uint32 gated)
{
    if (selection->ready && selection->gated == gated && selection->bits == bits && selection->mask == mask)
        return;
    if (!selection->indices)
        selection->indices = vid_index_create(region->face_count * 6);
    if (!selection->indices)
        runtime_error("HD terrain index allocation failed", region->face_count);
    uint8 selected[2372] = {0};
    uint8 reached[453] = {1};
    /* decoded child nodes always follow their parent */
    for (uint32 i = 0; i < 453; ++i)
    {
        const TSP_NODE *node = &region->nodes[i];
        if (!reached[i] || (gated && (!(node->visibility & bits) || !(node->regions & mask))))
            continue;
        if (node->face_count)
            memset(selected + (node->faces - region->faces), 1, node->face_count);
        else
        {
            for (uint32 j = 0; j < 3; ++j)
            {
                if (node->children[j])
                    reached[node->children[j] - region->nodes] = 1;
            }
        }
    }
    uint32 count = 0;
    uint32 *indices = vid_index_data(selection->indices);
    for (uint32 pass = 0; pass < HD_PASSES; ++pass)
    {
        uint32 first = count;
        for (uint32 i = 0; i < region->face_count; ++i)
        {
            uint32 flags = region->faces[i].page_flags;
            if (!selected[i] || (pass && (!(flags & 0x4000) || pass != 1 + ((flags >> 5) & 3))))
                continue;
            for (uint32 j = 0; j < 3; ++j)
            {
                indices[count++] = 3 * i + j;
            }
        }
        selection->count[pass] = count - first;
    }
    if (count)
        vid_index_commit(selection->indices, count);
    selection->ready = 1;
    selection->gated = (uint8)gated;
    selection->bits = bits;
    selection->mask = mask;
}

uint32 hd_scorch(void)
{
    return hd.selected && actors.light && terrain.light_enabled && !terrain.debug_mode;
}

uint32 hd_terrain(TSP_REGION *region, uint32 slot)
{
    if (!hd.selected)
        return 0;
    if (!region->face_count)
        return 1;
    HD_REGION *cache = &hd.regions[slot];
    if (cache->mesh && cache->id != compartments.loaded[slot])
        hd_forget_region(slot);
    if (!cache->mesh || cache->dirty_end)
    {
        cache->id = compartments.loaded[slot];
        hd_region_mesh(cache, region, compartments.anims[slot].count);
    }
    uint32 gated = active_module == 1 && !terrain.ignore_regions;
    hd_select_faces(&cache->visible[hd.active], region, gated ? terrain.region_bits : 0, gated ? terrain.region_mask : 0, gated);
    hd.regions_in_view[hd.active] |= 1u << slot;
    return 1;
}

static void hd_cache_mesh(VID_GEOMETRY *mesh, uint32 count, VID_VERTEX16 **copy)
{
    if (copy)
    {
        *copy = malloc(count * sizeof(**copy));
        if (!*copy)
            runtime_error("Partner geometry allocation failed", count);
        memcpy(*copy, vid_mesh_data_16(mesh), count * sizeof(**copy));
    }
    vid_mesh_static(mesh);
}

static void hd_body_mesh(HD_BODY *body, const MODEL_INSTANCE *playback, VID_VERTEX16 **copy)
{
    const MESH_POLYGONS *source = playback->mesh_polygons;
    body->source = source;
    body->vertices = source->count * 3;
    body->mesh = vid_mesh_create_16(body->vertices);
    if (!body->mesh)
        runtime_error("HD body mesh allocation failed", body->vertices);
    VID_VERTEX16 *vertices = vid_mesh_data_16(body->mesh);
    for (uint32 i = 0; i < source->count; ++i)
    {
        const MESH_FACE *face = &source->faces[i];
        uint32 uv[3] = {face->uv_attr[0], face->uv_attr[1], face->uv};
        uint32 left = 255, top = 255, right = 0, bottom = 0;
        for (uint32 j = 0; j < 3; ++j)
        {
            uint32 u = uv[j] & 255, v = (uv[j] >> 8) & 255;
            if (left > u)
                left = u;
            if (top > v)
                top = v;
            if (right < u)
                right = u;
            if (bottom < v)
                bottom = v;
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            uint32 id = face->grp[j];
            if (id >= MODEL_JOINT_LIMIT || id >= playback->mesh_vertices->count)
                runtime_error("HD joint group", id);
            const MESH_GROUP *group = &playback->mesh_vertices->grps[id];
            if (face->offset[j] >= group->count)
                runtime_error("HD joint vertex", id);
            const MESH_POINT *point = &group->points[face->offset[j]];
            VID_VERTEX16 *v = vertices++;
            *v = (VID_VERTEX16){0};
            v->pos[0] = (sint16)point->xy;
            v->pos[1] = (sint16)(point->xy >> 16);
            v->pos[2] = (sint16)point->z_pad;
            v->pos[3] = (sint16)id;
            v->uv[0] = uv[j] & 255;
            v->uv[1] = (uv[j] >> 8) & 255;
            for (uint32 k = 0; k < 3; ++k)
            {
                v->color[k] = (uint8)(face->color[j] >> (8 * k));
            }
            v->tex[0] = (uint16)(uv[1] >> 16);
            v->tex[1] = (uint16)(uv[0] >> 16);
            v->rect[0] = (uint16)(left | top << 8);
            v->rect[1] = (uint16)((right - left) | (bottom - top) << 8);
        }
    }
    hd_cache_mesh(body->mesh, body->vertices, copy);
}

static VID_GEOMETRY *hd_rigid_mesh(const SCENE_MATERIAL *material, uint32 count, const PLAYER_WEAPON_MOUNT *mount, VID_VERTEX16 **copy)
{
    VID_GEOMETRY *mesh = vid_mesh_create_16(count);
    if (!mesh)
        runtime_error("HD rigid mesh allocation failed", count);
    VID_VERTEX16 *v = vid_mesh_data_16(mesh);
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        const MODEL_FACE_LIST *list = material->faces[pass];
        if (!list)
            continue;
        for (uint32 i = 0; i < list->count; ++i)
        {
            const MODEL_FACE *face = &list->faces[i];
            uint32 left = 255, top = 255, right = 0, bottom = 0;
            for (uint32 j = 0; j < 3; ++j)
            {
                uint32 u = face->uv_attr[j] & 255, t = face->uv_attr[j] >> 8 & 255;
                if (left > u)
                    left = u;
                if (top > t)
                    top = t;
                if (right < u)
                    right = u;
                if (bottom < t)
                    bottom = t;
            }
            for (uint32 j = 0; j < 3; ++j, ++v)
            {
                uint32 idx = face->indices >> (10 * j) & 1023;
                *v = (VID_VERTEX16){0};
                memcpy(v->pos, model_point(material, idx), 3 * sizeof(sint16));
                if (mount)
                {
                    v->pos[3] = (sint16)mount->bone;
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        v->pos[axis] += mount->offset[axis];
                    }
                }
                uint32 rgb = material->colors[idx] & 0xFFFFFF;
                v->color[3] = !pass && rgb < 40 ? (uint8)rgb : 255;
                for (uint32 k = 0; k < 3; ++k)
                {
                    v->color[k] = (uint8)(rgb >> (k * 8));
                }
                v->uv[0] = face->uv_attr[j] & 255;
                v->uv[1] = face->uv_attr[j] >> 8 & 255;
                v->tex[0] = (uint16)(face->uv_attr[1] >> 16);
                v->tex[1] = (uint16)(face->uv_attr[0] >> 16);
                v->rect[0] = (uint16)(left | top << 8);
                v->rect[1] = (uint16)((right - left) | (bottom - top) << 8);
            }
        }
    }
    hd_cache_mesh(mesh, count, copy);
    return mesh;
}

static HD_TRANSFORM hd_transform(const MATRIX *matrix)
{
    HD_TRANSFORM pose;
    MATRIXF rotation;
    IdentityMatrixf(&rotation);
    for (uint32 i = 0; i < 3; ++i)
    {
        VECTORF row = {matrix->m[i][0] / 4096.0f, matrix->m[i][1] / 4096.0f, matrix->m[i][2] / 4096.0f};
        pose.scale[i] = NormalizeVectorf(&row, &row);
        rotation.m[i][0] = row.vx;
        rotation.m[i][1] = row.vy;
        rotation.m[i][2] = row.vz;
        pose.origin[i] = (float)matrix->t[i];
    }
    MatrixQuatf(&rotation, &pose.rotation);
    return pose;
}

static MATRIXF hd_model(const HD_TRANSFORM *a, const HD_TRANSFORM *b, float phase)
{
    QUATF rotation;
    MATRIXF model;
    SlerpQuatf(&a->rotation, &b->rotation, phase, &rotation);
    QuatMatrixf(&rotation, &model);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        float scale = hd_mix(a->scale[axis], b->scale[axis], phase);
        for (uint32 k = 0; k < 3; ++k)
        {
            model.m[axis][k] *= scale;
        }
        model.t[axis] = hd_mix(a->origin[axis], b->origin[axis], phase);
    }
    return model;
}

static HD_TRANSFORM hd_actor_transform(uint32 object, const MATRIX *matrix)
{
    HD_TRANSFORM pose = hd_transform(matrix);
    if (views[hd.active].mount == object)
    {
        const ACTOR_SLOT *gun = registered_actor_slot(object);
        MATRIXF basis, model = {0};
        float yaw = (gun->motion.rot.wrap.y & 0xFFFFFFF) / 65536.0f;
        float pitch = (sint32)gun->motion.rot.wrap.x / 65536.0f;
        look_basis((yaw + (sint32)gun->properties[13]) * RAD12, (pitch + (sint32)gun->properties[12]) * RAD12, &basis);
        for (uint32 i = 0; i < 3; ++i)
        {
            for (uint32 j = 0; j < 3; ++j)
                model.m[i][j] = basis.m[j][i];
            pose.origin[i] = (sint32)gun->motion.pos.axis[i] / 65536.0f + (sint32)gun->properties[11] * basis.m[2][i] * pose.scale[i];
        }
        MatrixQuatf(&model, &pose.rotation);
    }
    return pose;
}

static HD_BONE hd_joint(const HD_BODY *body, uint32 j, float phase)
{
    const HD_BONE *a = &body->previous.joints[j], *b = &body->current.joints[j];
    HD_BONE joint;
    SlerpQuatf(&a->rotation, &b->rotation, phase, &joint.rotation);
    joint.position.vx = hd_mix(a->position.vx, b->position.vx, phase);
    joint.position.vy = hd_mix(a->position.vy, b->position.vy, phase);
    joint.position.vz = hd_mix(a->position.vz, b->position.vz, phase);
    return joint;
}

static MATRIXF hd_attachment(const HD_BODY *body, const HD_RIGID *item, float phase)
{
    HD_BONE joint = hd_joint(body, item->bone, phase);
    MATRIXF root = hd_model(&body->previous.root, &body->current.root, phase), local, world;
    VECTORF delta;
    QuatMatrixf(&joint.rotation, &local);
    ApplyMatrixf(&local, &item->offset, &delta);
    local.t[0] = joint.position.vx + delta.vx;
    local.t[1] = joint.position.vy + delta.vy;
    local.t[2] = joint.position.vz + delta.vz;
    CompMatrixf(&root, &local, &world);
    return world;
}

static void hd_rigid(uint32 object, const MODEL_INSTANCE *playback, const MATRIX *matrix, uint32 start, uint32 part)
{
    const SCENE_MATERIAL *material = playback->material;
    if (!hd.selected || (start >= level_packets.cursor && !part) || !material || playback->blend || playback->clips || material->vertex_anim)
        return;
    uint32 count = 0;
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        if (material->faces[pass])
            count += 3 * material->faces[pass]->count;
    }
    if (!count)
        return;
    HD_ACTORS *list = &hd.actors[hd.active];
    uint32 idx = registered_actor_idx(object) * 4 + part;
    HD_RIGID *item = &list->props[idx];
    if (item->frame == list->frame)
        return;
    uint32 owner = actor_slot_handle(registered_actor_slot(object));
    if (item->mesh && (item->material != material || item->identity != material->identity || item->count != count))
    {
        vid_mesh_free(item->mesh);
        *item = (HD_RIGID){0};
    }
    if (!item->mesh)
        item->mesh = hd_rigid_mesh(material, count, NULL, NULL);
    HD_TRANSFORM pose = part ? hd_transform(matrix) : hd_actor_transform(object, matrix);
    item->bone = 0;
    if (part)
    {
        const ACTOR_PART *piece = &registered_actor_slot(object)->parts[part - 1];
        const HD_BODY *body = &list->bodies[registered_actor_idx(object)];
        if (piece->bone && piece->bone < body->groups && body->owner == owner && body->frame == list->frame && !body->weapon)
        {
            item->bone = piece->bone;
            item->offset = (VECTORF){(sint16)piece->offset.wrap.x, (sint16)piece->offset.wrap.y, (sint16)piece->offset.wrap.z};
        }
        else if (!piece->bone)
            for (uint32 i = 0; i < 3; ++i)
                pose.origin[i] = (sint32)piece->pos.axis[i] / 65536.0f;
    }
    uint32 cut = item->owner != owner || item->frame + 1 != list->frame;
    for (uint32 i = 0; i < 3; ++i)
    {
        if (fabsf(item->current.origin[i] - pose.origin[i]) > 1024)
            cut = 1;
    }
    item->previous = cut ? pose : item->current;
    item->current = pose;
    item->owner = owner;
    item->count = count;
    item->frame = list->frame;
    item->material = material;
    item->identity = material->identity;
    item->tint = part ? playback->tint / 128.0f : 1.0f;
    item->start = (uintptr)level_packets.data + start;
    item->end = (uintptr)level_packets.data + level_packets.cursor;
    list->rigid[list->prop_count++] = idx;
}

void hd_part(uint32 owner, uint32 index, uint32 start)
{
    if (!hd.selected || !owner || index >= 3 || (active_module == 2 && owner == actors.active_player))
        return;
    /* a detached helmet no longer has a playback parent */
    const ACTOR_PART *part = &registered_actor_slot(owner)->parts[index];
    hd_rigid(owner, &part->playback, &part->matrix, start, index + 1);
}

static void hd_draw_props(uint32 index, float params[][4])
{
    HD_ACTORS *list = &hd.actors[index];
    params[6][0] = 0;
    params[6][1] = 1;
    params[6][3] = hd.brightness;
    uint32 saved = index ? 0 : hd.fallen_count;
    for (uint32 n = 0; n < list->prop_count + saved; ++n)
    {
        const HD_RIGID *item = n < list->prop_count ? &list->props[list->rigid[n]] : &hd.fallen[n - list->prop_count].helmet;
        if (!item->mesh)
            continue;
        const HD_BODY *parent = n < list->prop_count ? &list->bodies[list->rigid[n] / 4] : &hd.fallen[n - list->prop_count];
        MATRIXF model = item->bone ? hd_attachment(parent, item, hd.phase) : hd_model(&item->previous, &item->current, hd.phase);
        for (uint32 i = 0; i < 3; ++i)
        {
            memcpy(params[53 + i], model.m[i], sizeof(model.m[i]));
            params[53 + i][3] = model.t[i];
        }
        params[56][0] = 1;
        params[56][1] = item->tint;
        vid_uniforms(&params[0][0], 57);
        vid_pass(hd.world.pass[0]);
        if (!vid_submit(item->mesh, NULL, 0, item->count))
            runtime_error("HD rigid submission failed", n);
    }
    params[56][0] = 0;
}

void hd_weapon_matrix(uint32 object, const uint32 *words)
{
    hd.weapon_owner = object;
    memcpy(&hd.weapon_matrix, words, sizeof(MATRIX));
}

static uint32 hd_fallen_soldier(const ACTOR_SLOT *actor)
{
    return active_module == 1 && (actor->kind == 0x1402 || actor->kind == 0x1405) && actor->initial_health && (sint32)actor->health <= 0;
}

uint32 hd_keep_helmet(uint32 object)
{
    const ACTOR_SLOT *actor = registered_actor_slot(object);
    const ACTOR_PART *part = &actor->parts[1];
    return hd.selected && hd_fallen_soldier(actor) && actor->part_count > 1 && part->bone && (part->flags & 0x27) == 1;
}

void hd_keep_body(uint32 object)
{
    const ACTOR_SLOT *actor = registered_actor_slot(object);
    if (!hd.selected || !hd_fallen_soldier(actor))
        return;
    HD_BODY *body = &hd.actors[0].bodies[registered_actor_idx(object)];
    if (!body->mesh || body->owner != actor_slot_handle(actor))
        return;
    /* transfer the last pose and mesh before the game recycles the actor */
    if (hd.fallen_count == hd.fallen_capacity)
    {
        uint32 capacity = hd.fallen_capacity ? hd.fallen_capacity * 2 : 16;
        HD_BODY *items = realloc(hd.fallen, capacity * sizeof(*items));
        if (!items)
            runtime_error("HD body allocation failed", capacity);
        hd.fallen = items;
        hd.fallen_capacity = capacity;
    }
    HD_BODY *saved = &hd.fallen[hd.fallen_count++];
    *saved = *body;
    saved->shadow_only = 0;
    saved->previous = saved->current;
    saved->source = NULL;
    saved->tint = 128;
    HD_RIGID *helmet = &hd.actors[0].props[registered_actor_idx(object) * 4 + 2];
    if (hd_keep_helmet(object) && helmet->mesh && helmet->owner == body->owner)
    {
        saved->helmet = *helmet;
        saved->helmet.previous = helmet->current;
        saved->helmet.material = NULL;
        saved->helmet.tint = 1.0f;
        *helmet = (HD_RIGID){0};
    }
    body->mesh = NULL;
    body->owner = 0;
}

static QUATF hd_joint_rotation(const MODEL_ROTATION *q)
{
    /* the model stores the conjugate orientation */
    QUATF raw = {
        {-(float)q->x, -(float)q->y, -(float)q->z, (float)q->w}
    };
    NormalizeQuatf(&raw, &raw);
    return raw;
}

static uint32 hd_sample_clip(const MODEL_CLIP *clip, uint32 frame, float fraction, uint32 count, HD_BONE *bones)
{
    if (!clip || frame >= clip->frame_count)
        return 0;
    /* each missing BSD sample stores distances to both keys in nibbles */
    const MODEL_FRAME *sample = &clip->frames[frame];
    uint32 back = sample->offsets & 15, ahead = sample->offsets >> 4;
    if (sample->samples && fraction && frame + 1 < clip->frame_count)
        ahead = 1 + (clip->frames[frame + 1].offsets >> 4);
    if (!ahead && !sample->samples)
        return 0;
    if (back > frame || frame + ahead >= clip->frame_count)
        return 0;
    const MODEL_FRAME *a = &clip->frames[frame - back], *b = &clip->frames[frame + ahead];
    if (!a->samples || !b->samples)
        return 0;
    if (count > a->joint_count)
        count = a->joint_count;
    if (count > b->joint_count)
        count = b->joint_count;
    MODEL_ROTATION first[MODEL_JOINT_LIMIT], last[MODEL_JOINT_LIMIT];
    unpack_model_rotations(a->samples, first, count);
    if (ahead)
        unpack_model_rotations(b->samples, last, count);
    float t = ahead ? (back + fraction) / (back + ahead) : 0;
    for (uint32 i = 0; i < count; ++i)
    {
        QUATF target = hd_joint_rotation(&first[i]);
        if (ahead)
        {
            QUATF to = hd_joint_rotation(&last[i]);
            SlerpQuatf(&target, &to, t, &target);
        }
        bones[i].rotation = target;
    }
    return count;
}

static void hd_upper_body(const ACTOR_SLOT *actor, const MODEL_CLIP_SET *clips, uint32 count, HD_BONE *bones)
{
    if (clips->count <= 0x18 || !clips->entries[0x18])
        return;
    const MODEL_CLIP *aim = clips->entries[0x18];
    float pitch = (sint32)actor->motion.rot.wrap.x / 67108864.0f;
    float frame = fmaxf(0, fminf(aim->frame_count - 1.0f, (pitch + 0.5f) * aim->frame_count + 1.0f));
    HD_BONE overlay[MODEL_JOINT_LIMIT];
    uint32 end = hd_sample_clip(aim, (uint32)frame, frame - (uint32)frame, count, overlay);
    for (uint32 i = 9; i < end; ++i)
    {
        if (i < 14)
            SlerpQuatf(&bones[i].rotation, &overlay[i].rotation, 0.75f, &bones[i].rotation);
        else
            bones[i].rotation = overlay[i].rotation;
    }
    uint32 weapon = actor->inventory.selection.active.kind;
    if (weapon == 3 || weapon == 10)
    {
        end = hd_sample_clip(clips->entries[0x17], actor->player.throw_frame, 0, count, overlay);
        for (uint32 i = 14; i < end && i < 22; ++i)
            bones[i].rotation = overlay[i].rotation;
    }
}

static void hd_joint_positions(const MODEL_JOINT *node, uint32 count, HD_BONE *bones, const VECTORF *origin, const MATRIXF *parent)
{
    for (; node && node->idx < count; node = node->sibling)
    {
        HD_BONE *joint = &bones[node->idx];
        VECTORF offset = {node->translation.x, node->translation.y, node->translation.z};
        VECTORF delta;
        ApplyMatrixf(parent, &offset, &delta);
        joint->position = (VECTORF){origin->vx + delta.vx, origin->vy + delta.vy, origin->vz + delta.vz};
        if (node->child)
        {
            /* rotations are model-space, only offsets inherit the parent */
            MATRIXF rotation;
            QuatMatrixf(&joint->rotation, &rotation);
            hd_joint_positions(node->child, count, bones, &joint->position, &rotation);
        }
    }
}

static void hd_sample_pose(const ACTOR_SLOT *actor, const MODEL_INSTANCE *playback, uint32 count, HD_BONE *bones)
{
    for (uint32 i = 0; i < count; ++i)
    {
        bones[i].rotation = hd_joint_rotation(&playback->cur_pose[i]);
        bones[i].position = (VECTORF){playback->joint_pos[i].x, playback->joint_pos[i].y, playback->joint_pos[i].z};
    }
    VECTORF root = {(sint16)playback->root.wrap.x, (sint16)playback->root.wrap.y, (sint16)playback->root.wrap.z};
    if (playback->transition <= 4 && playback->cached_clip == playback->clip && playback->clip < playback->clips->count)
    {
        const MODEL_CLIP *clip = playback->clips->entries[playback->clip];
        uint32 frame = playback->cached_frame;
        uint32 body = playback == &actor->body_playback;
        float fraction = 0;
        if (body && !playback->transition && (actor->player.body.frame >> 16) == frame && clip && frame + 1 < clip->frame_count)
        {
            fraction = (actor->player.body.frame & 65535) / 65536.0f;
            uint32 packed = clip->frames[frame + 1].root;
            root.vx = hd_mix(root.vx, (sint32)(packed << 22) >> 22, fraction);
            root.vy = hd_mix(root.vy, (sint32)(packed << 11) >> 21, fraction);
            root.vz = hd_mix(root.vz, (sint32)(packed << 1) >> 22, fraction);
        }
        uint32 sampled = hd_sample_clip(clip, frame, fraction, count, bones);
        if (playback->transition)
        {
            float weight = 1.0f - playback->transition * 0.25f;
            for (uint32 i = 0; i < sampled; ++i)
            {
                QUATF previous = hd_joint_rotation(&playback->prev_pose[i]);
                SlerpQuatf(&previous, &bones[i].rotation, weight, &bones[i].rotation);
            }
        }
        if (body && playback->cur_pose == actor->upper_body)
            hd_upper_body(actor, playback->clips, sampled, bones);
    }
    MATRIXF identity;
    IdentityMatrixf(&identity);
    hd_joint_positions(playback->skeleton, count, bones, &root, &identity);
}

void hd_actor(uint32 object, const MODEL_INSTANCE *playback, uint32 start)
{
    if (hd.selected && !playback->clips && !(registered_actor_slot(object)->flags & 1))
        hd_rigid(object, playback, &registered_actor_slot(object)->matrix, start, 0);
    if (!hd.selected || !playback->clips || !playback->cur_pose || (playback->blend && !hd_fallen_soldier(registered_actor_slot(object))) || !playback->mesh_polygons || !playback->mesh_vertices || !playback->mesh_polygons->count)
        return;
    const ACTOR_SLOT *actor = registered_actor_slot(object);
    uint32 weapon = active_module == 1 ? actor->kind == 1 : object == actors.active_player;
    if (weapon && (start == level_packets.cursor || object != hd.weapon_owner))
        return;
    uint32 index = registered_actor_idx(object);
    HD_ACTORS *list = &hd.actors[hd.active];
    HD_BODY *body = &list->bodies[index];
    uint32 owner = actor_slot_handle(actor);
    if (body->mesh && (body->owner != owner || body->source != playback->mesh_polygons))
    {
        vid_mesh_free(body->mesh);
        /* a clip may swap mesh variants on the same skeleton */
        if (body->owner != owner || body->groups != playback->mesh_vertices->count || body->weapon != weapon)
            *body = (HD_BODY){0};
        body->mesh = NULL;
    }
    if (!body->mesh)
        hd_body_mesh(body, playback, NULL);
    HD_BODY_POSE pose = {0};
    body->weapon = weapon;
    pose.root = weapon ? hd_transform(&hd.weapon_matrix) : hd_actor_transform(object, &actor->matrix);
    body->groups = playback->mesh_vertices->count;
    if (body->groups > MODEL_JOINT_LIMIT)
        runtime_error("HD joint count", body->groups);
    hd_sample_pose(actor, playback, body->groups, pose.joints);
    if (body->frame != list->frame)
    {
        list->visible[list->count++] = index;
        body->previous = body->owner == owner && body->frame + 1 == list->frame ? body->current : pose;
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        if (fabsf(body->previous.root.origin[i] - pose.root.origin[i]) > 1024)
            body->previous = pose;
    }
    if (lan_coop() && actor->steering.allocation && body->owner == owner && body->frame + 1 == list->frame)
    {
        // damp uneven snapshot spacing without moving the collision shapes
        const HD_TRANSFORM *previous = &body->previous.root;
        for (uint32 i = 0; i < 3; ++i)
        {
            pose.root.origin[i] = hd_mix(previous->origin[i], pose.root.origin[i], 0.65f);
        }
        QUATF rotation;
        SlerpQuatf(&previous->rotation, &pose.root.rotation, 0.65f, &rotation);
        pose.root.rotation = rotation;
    }
    body->current = pose;
    body->owner = owner;
    body->frame = list->frame;
    body->shadow_only = start == level_packets.cursor;
    body->tint = hd_fallen_soldier(actor) ? 128 : playback->tint;
    body->start = (uintptr)level_packets.data + start;
    body->end = (uintptr)level_packets.data + level_packets.cursor;
}

static MATRIXF original_camera(void)
{
    MATRIXF view;
    for (uint32 i = 0; i < 3; ++i)
    {
        view.t[i] = (float)level_disp.camera.t[i];
        for (uint32 j = 0; j < 3; ++j)
        {
            view.m[i][j] = level_disp.camera.m[i][j] / 4096.0f;
        }
    }
    return view;
}

static float original_project(const MATRIXF *m, float x, float y, float z, sint32 *sx, sint32 *sy)
{
    float q[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        q[i] = m->t[i] + m->m[i][0] * x + m->m[i][1] * y + m->m[i][2] * z;
    }
    if (q[2] < 1 || q[2] >= 8192)
        return 0;
    float scale = level_disp.proj / q[2];
    *sx = (sint32)(level_disp.width * 0.5f + q[0] * scale);
    *sy = (sint32)(level_disp.height * 0.5f + q[1] * scale);
    return q[2];
}

static void original_triangles(POLY_GT3 *packet, const MATRIXF *bones, const VID_VERTEX16 *v, uint32 count)
{
    for (uint32 i = 0; i < count; i += 3, v += 3)
    {
        POLY_GT3 poly = {0};
        setPolyGT3(&poly);
        float sum = 0;
        uint32 j;
        for (j = 0; j < 3; ++j)
        {
            const sint16 *p = v[j].pos;
            sint32 x, y;
            float depth = original_project(&bones[p[3]], p[0], p[1], p[2], &x, &y);
            if (!depth || x < -1024 || x > 1023 || y < -1024 || y > 1023)
                break;
            sum += depth;
            poly.p[j].xy.xy = (uint16)x | (uint32)(uint16)y << 16;
            memcpy(&poly.p[j].rgbc, v[j].color, 3);
            poly.p[j].uv.u = (uint8)v[j].uv[0];
            poly.p[j].uv.v = (uint8)v[j].uv[1];
        }
        if (j != 3 || sum < 48)
            continue;
        poly.p[0].attr = v->tex[1];
        poly.p[1].attr = v->tex[0];
        *packet = poly;
        AddPrim(level_disp.ordering + (uint32)(sum / 48), packet);
        ++packet;
    }
}

static void original_partner(HD_PARTNER *model)
{
    HD_BODY_POSE *pose = &model->body.current;
    MATRIXF view = original_camera(), root = hd_model(&pose->root, &pose->root, 1), transform, bones[MODEL_JOINT_LIMIT];
    CompMatrixf(&view, &root, &transform);
    for (uint32 j = 0; j < model->body.groups; ++j)
    {
        MATRIXF local;
        QuatMatrixf(&pose->joints[j].rotation, &local);
        memcpy(local.t, &pose->joints[j].position, sizeof(local.t));
        CompMatrixf(&transform, &local, &bones[j]);
    }
    // campaign packet storage has no allowance for extra players
    uint32 count = (model->body.vertices + (model->gun ? model->vertices : 0)) / 3;
    if (model->capacity < count)
    {
        gpu_packet_free(model->packets);
        model->packets = gpu_packet_alloc(count * sizeof(*model->packets));
        if (!model->packets)
            runtime_error("Partner packet allocation failed", count);
        model->capacity = count;
    }
    original_triangles(model->packets, bones, model->geometry, model->body.vertices);
    if (model->gun)
        original_triangles(model->packets + model->body.vertices / 3, bones, model->gun, model->vertices);
}

void hd_partner(uint32 object)
{
    HD_PARTNER *model = partners + registered_actor_slot(object)->player.port;
    const SCENE_MATERIAL *source = model->source;
    if (!source)
        return;
    ACTOR_SLOT *actor = registered_actor_slot(object);
    HD_BODY *body = &model->body;
    if (!body->mesh)
    {
        MODEL_INSTANCE playback = {0};
        playback.mesh_vertices = source->mesh_vertices;
        playback.mesh_polygons = source->mesh_polygons;
        hd_body_mesh(body, &playback, &model->geometry);
        body->groups = source->mesh_vertices->count;
        if (body->groups > MODEL_JOINT_LIMIT)
            runtime_error("Partner joint count", body->groups);
        body->tint = 128;
    }
    uint32 moving = abs(actor->motion.vel.x >> 16) + abs(actor->motion.vel.z >> 16) > 1;
    uint32 clip = actor->player.flags & 2 ? (moving ? 3 : 1) : (moving ? 14 : 8);
    if (clip >= source->clips->count || !source->clips->entries[clip])
        clip = 0;
    const MODEL_CLIP *action = source->clips->entries[clip];
    if (!action || !action->frame_count)
        return;
    uint32 tick = hd.actors[0].frame;
    uint32 frame = tick % action->frame_count;
    HD_BODY_POSE pose = {0};
    if (!hd_sample_clip(action, frame, 0, body->groups, pose.joints))
        return;
    hd_upper_body(actor, source->clips, body->groups, pose.joints);
    uint32 kind = actor->inventory.selection.active.kind;
    if (model->kind != kind + 1)
    {
        if (model->weapon)
            vid_mesh_free(model->weapon);
        free(model->gun);
        model->gun = NULL;
        model->weapon = NULL;
        model->kind = kind + 1;
        if (kind < 13 && kind != 7 && player_weapon_mounts[kind].bone < body->groups)
        {
            const SCENE_MATERIAL *material = &level_scene.extra_materials[2 + kind - (kind > 7)];
            uint32 vertices = 0;
            for (uint32 pass = 0; pass < 2; ++pass)
            {
                if (material->faces[pass])
                    vertices += material->faces[pass]->count * 3;
            }
            if (vertices && material->identity == player_weapon_mounts[kind].model)
            {
                model->vertices = vertices;
                model->weapon = hd_rigid_mesh(material, vertices, &player_weapon_mounts[kind], &model->gun);
            }
        }
    }
    uint32 packed = action->frames[frame].root;
    VECTORF root = {(sint32)(packed << 22) >> 22, (sint32)(packed << 11) >> 21, (sint32)(packed << 1) >> 22};
    MATRIXF identity;
    IdentityMatrixf(&identity);
    hd_joint_positions(source->skeleton, body->groups, pose.joints, &root, &identity);
    memcpy(actor->player.body.pos.axis, actor->motion.pos.axis, sizeof(actor->motion.pos.axis));
    multiplayer_build_body_matrix(object);
    pose.root = hd_transform(&actor->body_matrix);
    body->previous = body->owner == object && body->frame + 1 == tick ? body->current : pose;
    body->current = pose;
    body->owner = object;
    body->frame = tick;
    if (!hd.selected)
        original_partner(model);
}

static VID_MATERIAL *hd_partner_pass(HD_PARTNER *model)
{
    if (!model->pass)
    {
        model->pass = vid_mat_create();
        if (!model->pass)
            runtime_error("Partner material allocation failed", 0);
        VID_MATERIAL_DATA *data = vid_mat_data(model->pass);
        *data = *vid_mat_read(hd.body.pass[0]);
        data->texture = model->texture;
        vid_mat_commit(model->pass);
    }
    return model->pass;
}

static void hd_draw_bodies(uint32 index, uint32 source, const float *projection)
{
    HD_ACTORS *list = &hd.actors[source];
    const HD_CAMERA *camera = hd_camera(index);
    float phase = hd.phase;
    uint32 saved = source == index && !index ? hd.fallen_count : 0;
    uint32 partner = !index && !source && lan_coop() ? online_capacity() : 0;
    for (uint32 i = 0; i < list->count + saved + partner; ++i)
    {
        HD_PARTNER *partner_slot = i < list->count + saved ? NULL : partners + (i - list->count - saved);
        if (partner_slot && partner_slot->body.frame != list->frame)
            continue;
        const HD_BODY *body = i < list->count ? &list->bodies[list->visible[i]] : i < list->count + saved ? &hd.fallen[i - list->count] : &partner_slot->body;
        if (!body->mesh)
            continue;
        if ((!projection && body->weapon) || (projection && body->shadow_only))
            continue;
        if (source != index && !hd.actors[index].bodies[list->visible[i]].weapon && hd.actors[index].bodies[list->visible[i]].frame == hd.actors[index].frame)
            continue;
        const HD_BODY_POSE *a = &body->previous, *b = &body->current;
        float params[72][4] = {0};
        MATRIXF model, transform;
        model = hd_model(&a->root, &b->root, phase);
        if (body->weapon)
            transform = model;
        else
            CompMatrixf(projection ? &camera->view : &hd.light[index], &model, &transform);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            memcpy(params[axis], transform.m[axis], sizeof(transform.m[axis]));
            params[axis][3] = transform.t[axis];
            const float *row = camera->view.m[axis];
            params[4][axis] = 1.0f / sqrtf(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]);
        }
        if (projection)
            memcpy(params[3], projection, sizeof(params[3]));
        else
            params[7][0] = 1.0f;
        if (body->weapon)
        {
            /* camera-relative hands use the original fixed lens and foreground depth */
            float gain = 133.0f / camera->projection;
            params[3][0] *= gain;
            params[3][1] *= gain;
            params[7][1] = 1.0f;
            memset(params[4], 0, sizeof(params[4]));
        }
        params[4][3] = body->tint / 128.0f;
        memcpy(params[5], hd.fog[index], sizeof(params[5]));
        params[6][1] = 1.0f;
        params[6][3] = hd.brightness;
        for (uint32 j = 0; j < body->groups; ++j)
        {
            HD_BONE joint = hd_joint(body, j, phase);
            memcpy(params[8 + 2 * j], joint.rotation.v, sizeof(joint.rotation.v));
            memcpy(params[9 + 2 * j], &joint.position, 3 * sizeof(float));
        }
        const HD_RIGID *helmet = i < list->count ? &list->props[list->visible[i] * 4 + 2] : &body->helmet;
        if (helmet->mesh && helmet->bone && helmet->frame == body->frame && helmet->owner == body->owner)
            params[7][2] = (float)helmet->bone;
        vid_uniforms(&params[0][0], 8 + 2 * body->groups);
        vid_pass(!projection ? hd.shadow.pass[0] : partner_slot ? hd_partner_pass(partner_slot) : hd.body.pass[0]);
        if (!vid_submit(body->mesh, NULL, 0, body->vertices))
            runtime_error("HD actor submission failed", i);
        if (partner_slot && partner_slot->weapon && !vid_submit(partner_slot->weapon, NULL, 0, partner_slot->vertices))
            runtime_error("Partner weapon submission failed", i);
    }
}

static uint32 hd_has_casters(void)
{
    if (hd.fallen_count || lan_coop())
        return 1;
    for (uint32 i = 0; i < hd.count; ++i)
    {
        const HD_ACTORS *list = &hd.actors[i];
        for (uint32 j = 0; j < list->count; ++j)
        {
            if (!list->bodies[list->visible[j]].weapon)
                return 1;
        }
    }
    return 0;
}

static void hd_draw_shadows(void)
{
    uint32 recording = 0;
    for (uint32 i = 0; i < hd.count; ++i)
    {
        const HD_CAMERA *camera = hd_camera(i);
        if (!camera || !hd_has_casters())
            continue;
        /* authored overhead light, positive Y points down in game space */
        const float extent = 2048.0f;
        const float depth = 4096.0f;
        const float pitch = 2.0f * extent / HD_SHADOW_SIZE;
        MATRIXF *light = &hd.light[i];
        *light = (MATRIXF){
            {{1.0f / extent, -0.5f / extent, 0}, {0, 0.25f / extent, 1.0f / extent}, {0, 1.0f / depth, 0}}
        };
        light->t[0] = -floorf((camera->eye.vx - 0.5f * camera->eye.vy) / pitch) * pitch / extent;
        light->t[1] = -floorf((camera->eye.vz + 0.25f * camera->eye.vy) / pitch) * pitch / extent;
        light->t[2] = -camera->eye.vy / depth;
        if (!recording && !vid_begin(0, 0, 0))
            runtime_error("Cannot begin HD shadow pass", i);
        if (!(recording ? vid_target_next_part(i) : vid_target_select_depth_layer(hd.depth, i)))
            runtime_error("Cannot select HD shadow layer", i);
        recording = 1;
        vid_viewport((VID_RECT){0, 0, HD_SHADOW_SIZE, HD_SHADOW_SIZE});
        hd_draw_bodies(i, i, NULL);
        if (hd.count == 2)
            hd_draw_bodies(i, !i, NULL);
    }
    if (recording && !vid_end())
        runtime_error("Cannot finish HD shadow pass", 0);
}

static void hd_draw_world(uint32 index, VID_RECT viewport)
{
    const HD_CAMERA *camera = hd_camera(index);
    if (!camera || (!hd.regions_in_view[index] && !hd.actors[index].count && !hd.actors[index].prop_count && !hd.fallen_count))
        return;
    float params[57][4] = {0};
    memcpy(params[51], hd.point[index], sizeof(hd.point[index]));
    for (uint32 i = 0; i < 3; ++i)
    {
        memcpy(params[i], camera->view.m[i], sizeof(camera->view.m[i]));
        params[i][3] = camera->view.t[i];
    }
    float near_z = 1.0f, far_z = camera->far_depth;
    if (far_z <= near_z)
        return;
    float height = hd.layer[index].area.h;
    float aspect = (float)viewport.w / viewport.h;
    params[3][0] = camera->projection * (4.0f / 3.0f) * hd.count / (256.0f * aspect);
    params[3][1] = -2.0f * camera->projection / height;
    params[3][2] = (far_z + near_z) / (far_z - near_z);
    params[3][3] = -2.0f * far_z * near_z / (far_z - near_z);
    params[4][0] = camera->eye.vx;
    params[4][1] = camera->eye.vy;
    params[4][2] = camera->eye.vz;
    params[4][3] = (float)hd.color_count[index];
    memcpy(params[5], hd.fog[index], sizeof(hd.fog[index]));
    for (uint32 i = 0; i < 40; ++i)
    {
        uint32 c = hd.colors[index][i];
        for (uint32 k = 0; k < 3; ++k)
        {
            params[7 + i][k] = (float)((c >> (8 * k)) & 255);
        }
    }
    if (hd_has_casters())
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            memcpy(params[47 + i], hd.light[index].m[i], sizeof(hd.light[index].m[i]));
            params[47 + i][3] = hd.light[index].t[i];
        }
        params[6][2] = 1.0f;
        params[50][0] = (float)index;
        params[50][1] = 1.0f / HD_SHADOW_SIZE;
        params[50][2] = 2.0f / 8192.0f;
    }
    uint32 offset[4] = {0};
    for (uint32 pass = 0; pass < HD_PASSES; ++pass)
    {
        if (pass == 1)
        {
            hd_draw_props(index, params);
            hd_draw_bodies(index, index, params[3]);
        }
        uint32 started = 0;
        for (uint32 i = 0; i < 4; ++i)
        {
            HD_REGION *cache = &hd.regions[i];
            HD_SELECTION *selection = &cache->visible[index];
            if (!(hd.regions_in_view[index] & (1u << i)) || !selection->count[pass])
                continue;
            if (!started)
            {
                params[6][3] = hd.brightness;
                params[6][0] = (float)pass;
                params[6][1] = hd_alpha(pass);
                vid_uniforms(&params[0][0], 57);
                vid_pass(hd.world.pass[pass]);
                started = 1;
            }
            if (!vid_submit(cache->mesh, selection->indices, offset[i], selection->count[pass]))
                runtime_error("HD terrain submission failed", i);
            offset[i] += selection->count[pass];
        }
    }
}

static void hd_reserve(HD_LAYER *layer)
{
    if (layer->capacity < layer->used + 6)
    {
        uint32 capacity = layer->capacity ? layer->capacity * 2 : 4096;
        VID_GEOMETRY *mesh = vid_mesh_create_2d(capacity);
        if (!mesh)
            runtime_error("HD layer allocation failed", capacity);
        VID_VERTEX2D *vertices = vid_mesh_data_2d(mesh);
        if (layer->mesh)
        {
            memcpy(vertices, layer->vertices, layer->used * sizeof(*vertices));
            vid_mesh_free(layer->mesh);
        }
        layer->mesh = mesh;
        layer->vertices = vertices;
        layer->capacity = capacity;
    }
    if (layer->count == layer->batch_capacity)
    {
        uint32 capacity = layer->batch_capacity ? layer->batch_capacity * 2 : 128;
        HD_BATCH *batches = realloc(layer->batches, capacity * sizeof(*batches));
        if (!batches)
            runtime_error("HD batch allocation failed", capacity);
        layer->batches = batches;
        layer->batch_capacity = capacity;
    }
}

typedef struct
{
    const void *packet, *owner, *scene;
    const SVECTOR *points;
    const HD_FX *fx;
    uint32 style, additive, moon, surface;
    SVECTOR corners[4];
} HD_STYLE;

static HD_STYLE styles[2048];

void hd_names(uint32 channel)
{
#if USE_NET
    if (!online_playing() || (!lan_coop() && channel != (online_slot() & 1)))
        return;
    for (uint32 i = 0; i < online_capacity() && level_text.count < 50; ++i)
    {
        if (i == online_slot() || !online_present(i))
            continue;
        const char *name = online_name(i);
        sint32 x = 256, y = 32;
        if (!hd.selected)
        {
            const ACTOR_SLOT *a = registered_actor_slot(actors.players[i]);
            MATRIXF camera = original_camera();
            if (!a->health || !original_project(&camera, (sint32)a->motion.pos.axis[0] / 65536.0f, ((sint32)a->motion.pos.axis[1] - (float)a->col_height) / 65536.0f - 58, (sint32)a->motion.pos.axis[2] / 65536.0f, &x, &y))
                continue;
            if (x < 0 || y < 0 || x >= (sint32)level_disp.width || y >= (sint32)level_disp.height)
                continue;
        }
        LEVEL_TEXT_ROW *row = &level_text.rows[level_text.count++];
        *row = (LEVEL_TEXT_ROW){.text = name, .x = (uint16)(x - strlen(name) * 6), .y = (uint16)y, .r = online_coop() ? 80 : 210, .g = online_coop() ? 180 : 120, .b = 90, .mask = 1u << channel, .id = (uint8)(240 + i)};
    }
#endif
}

static HD_STYLE *hd_packet(const void *packet)
{
    uint32 slot = ((uintptr)packet >> 2) % 2048;
    for (uint32 i = 0; i < 2048; ++i)
    {
        if (!styles[slot].packet || styles[slot].packet == packet)
            return &styles[slot];
        slot = (slot + 1) % 2048;
    }
    return NULL;
}

void hd_style(const void *packet, uint32 style)
{
    HD_STYLE *entry = hd.selected ? hd_packet(packet) : NULL;
    if (entry)
        *entry = (HD_STYLE){.packet = packet, .style = style};
}

void hd_motion(const void *packet, const void *owner, const void *scene)
{
    HD_STYLE *entry = hd.selected ? hd_packet(packet) : NULL;
    if (entry)
        *entry = (HD_STYLE){.packet = packet, .style = HD_FILTER, .owner = owner, .scene = scene};
}

void hd_mark(const void *packet, const SVECTOR *points)
{
    HD_STYLE *entry = hd.selected ? hd_packet(packet) : NULL;
    if (entry)
        *entry = (HD_STYLE){.packet = packet, .style = HD_FILTER, .points = points, .moon = points == level_sky.corners, .surface = points != level_sky.corners};
}

static void hd_effect(const void *packet, const void *owner, uint32 handle, uint32 kind, uint32 orientation, FX_POSE pose)
{
    HD_STYLE *entry = hd_packet(packet);
    if (!entry)
        return;
    HD_LAYER *layer = &hd.layer[hd.active];
    uint32 tick = layer->tick + 1;
    uint32 slot = ((uintptr)owner >> 3) % 2048;
    for (uint32 i = 0; i < 2048; ++i)
    {
        HD_FX *fx = &layer->particles[slot];
        if (fx->owner != owner && fx->owner && tick - fx->tick <= 1)
        {
            slot = (slot + 1) % 2048;
            continue;
        }
        uint32 cut = fx->owner != owner || fx->tick + 1 != tick || fx->handle != handle || fx->kind != kind;
        for (uint32 k = 0; k < 3; ++k)
        {
            if (fabsf(fx->current.a[k] - pose.a[k]) > 1024.0f || ((kind == FX_STREAK || kind == FX_TRACER) && fabsf(fx->current.b[k] - pose.b[k]) > 1024.0f))
                cut = 1;
        }
        fx->previous = cut ? pose : fx->current;
        fx->current = pose;
        fx->owner = owner;
        fx->kind = kind;
        fx->handle = handle;
        fx->tick = tick;
        fx->orientation = orientation;
        *entry = (HD_STYLE){.packet = packet, .style = HD_FILTER, .fx = fx};
        return;
    }
}

void hd_quad(const void *packet, const void *owner, const uint32 *pos, uint32 angle, uint32 scale, uint32 width, uint32 height, const EFFECT_TEXTURE *tex)
{
    if (!hd.selected)
        return;
    FX_POSE pose = {0};
    for (uint32 i = 0; i < 3; ++i)
        pose.a[i] = (sint32)pos[i] / 65536.0f;
    pose.a[3] = (angle & 4095) * RAD12;
    pose.b[0] = width * ((sint32)scale / 4096.0f);
    pose.b[1] = height * ((sint32)scale / 4096.0f);
    uint32 material = tex ? (uint32)tex->x | (uint32)tex->y << 16 : 0;
    hd_effect(packet, owner, material, FX_SMOKE, 1, pose);
}

void hd_smoke(const void *packet, const uint32 *pos, uint32 angle, uint32 scale, uint32 width, uint32 height, const EFFECT_TEXTURE *tex)
{
    hd_quad(packet, pos, pos, angle, scale, width, height, tex);
}

void hd_explosion_fire(const void *packet)
{
    HD_STYLE *entry = hd.selected ? hd_packet(packet) : NULL;
    if (entry && entry->fx)
        entry->additive = 1;
}

void hd_sprite(const void *packet, uint32 object, const BILLBOARD_BANK *bank, const EFFECT_PARTICLE *particle, uint32 trail)
{
    if (!hd.selected)
        return;
    FX_POSE pose = {0};
    for (uint32 i = 0; i < 3; ++i)
        pose.a[i] = (sint32)particle->pos.axis[i] / 65536.0f;
    pose.a[3] = trail ? 10.0f - particle->life : (float)bank->width;
    pose.b[3] = bank->height * 1.6f;
    hd_effect(packet, particle, actor_slot_handle(registered_actor_slot(object)), trail ? FX_TRAIL : FX_BILLBOARD, bank->orientation, pose);
}

void hd_impact_trail(const void *packet, const IMPACT_TRAIL *trail)
{
    if (!hd.selected)
        return;
    if (trail->flags & 8)
    {
        HD_STYLE *entry = hd_packet(packet);
        if (entry)
        {
            *entry = (HD_STYLE){.packet = packet, .style = HD_FILTER, .points = entry->corners};
            memcpy(entry->corners, trail->corners, sizeof(entry->corners));
        }
        return;
    }
    FX_POSE pose = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        pose.b[i] = (sint32)trail->prev_pos.axis[i] / 65536.0f;
        pose.a[i] = 2.0f * ((sint32)trail->pos.axis[i] / 65536.0f) - pose.b[i];
    }
    pose.a[3] = 0.5f;
    hd_effect(packet, trail, 0, FX_STREAK, 4, pose);
}

void hd_tracer(const void *packet, uint32 object, const uint32 *head, const uint32 *tail)
{
    if (!hd.selected)
        return;
    const ACTOR_SLOT *actor = registered_actor_slot(object);
    FX_POSE pose = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        pose.a[i] = (sint32)head[i] / 65536.0f;
        pose.b[i] = (sint32)tail[i] / 65536.0f;
    }
    hd_effect(packet, actor, actor_slot_handle(actor), FX_TRACER, 4, pose);
    hd_explosion_fire(packet);
}

void hd_streak(const void *packet, uint32 object, const PARTICLE_STREAK *streak, uint32 shift, uint32 vertices)
{
    if (!hd.selected)
        return;
    FX_POSE pose = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        pose.a[i] = (sint32)streak->start.axis[i] / 65536.0f;
        pose.b[i] = (sint32)streak->end.axis[i] / 65536.0f;
    }
    pose.a[3] = 1.0f / (1u << (shift & 31));
    hd_effect(packet, streak, actor_slot_handle(registered_actor_slot(object)), FX_STREAK, vertices, pose);
    if (vertices == 4)
        hd_explosion_fire(packet);
}

void hd_debris(const void *packet, uint32 object, const BURST_PARTICLE *particle, sint32 scale)
{
    if (!hd.selected)
        return;
    FX_POSE pose = {0};
    for (uint32 i = 0; i < 3; ++i)
        pose.a[i] = (sint32)particle->pos.axis[i] / 65536.0f;
    VECTORF angles = {(sint16)particle->rot.wrap.x * RAD12, (sint16)particle->rot.wrap.y * RAD12, (sint16)particle->rot.wrap.z * RAD12};
    MATRIXF rotation;
    QUATF q;
    RotMatrixYXZf(&angles, &rotation);
    MatrixQuatf(&rotation, &q);
    memcpy(pose.b, q.v, sizeof(pose.b));
    pose.a[3] = scale / 65536.0f;
    hd_effect(packet, particle, actor_slot_handle(registered_actor_slot(object)), FX_DEBRIS, particle->triangle, pose);
}

static void hd_effect_corner(VID_VERTEX2D *v, const HD_FX *fx, uint32 corner, uint32 count, uint32 index)
{
    static const uint8 order[4][4] = {
        {0, 1, 2, 3},
        {1, 3, 0, 2},
        {2, 0, 3, 1},
        {3, 2, 1, 0},
    };
    uint32 point = fx->kind == FX_BILLBOARD || fx->kind == FX_SMOKE ? order[fx->orientation & 3][corner] : corner;
    float x = point & 1 ? 1.0f : -1.0f, y = point & 2 ? 1.0f : -1.0f;
    if (fx->kind == FX_STREAK || fx->kind == FX_TRACER)
    {
        x = count == 3 && corner == 2 ? 0.0f : -x;
        y = (float)(corner >> 1);
    }
    else if (fx->kind == FX_DEBRIS)
    {
        const BURST_PARTICLE *particle = fx->owner;
        if (fx->orientation && corner == 3)
            x = -1.0f;
        x *= particle->width * fx->current.a[3];
        y *= particle->height * fx->current.a[3];
    }
    else if (fx->kind == FX_TRAIL && corner >= 2)
        y = 0;
    v->tex[2] |= 1024 | 2048;
    v->pos[0] = x;
    v->pos[1] = y;
    v->pos[2] = (float)index;
    v->pos[3] = (float)fx->kind;
}

static sint32 (*hd_motion_delta(HD_LAYER *layer, const HD_STYLE *entry, const GpuDrawPrimitive *p))[2]
{
    if (!entry || !entry->owner || p->count < 3)
        return NULL;
    const POLY_FT4 *quad = entry->packet;
    uint32 slot = ((uintptr)entry->owner >> 3) % 1024;
    for (uint32 i = 0; i < 1024; ++i)
    {
        if (layer->motion[slot].owner == entry->owner || layer->tick - layer->motion[slot].tick > 1 || !layer->motion[slot].owner)
        {
            if (layer->motion[slot].tick == layer->tick)
                return layer->motion[slot].delta;
            uint32 reset = layer->motion[slot].owner != entry->owner || layer->motion[slot].scene != entry->scene || layer->motion[slot].tick + 1 != layer->tick;
            for (uint32 j = 0; j < 4; ++j)
            {
                sint32 *xy = layer->motion[slot].xy[j], *d = layer->motion[slot].delta[j];
                sint32 x = quad->p[j].xy.x;
                sint32 y = quad->p[j].xy.y;
                d[0] = xy[0] - x;
                d[1] = xy[1] - y;
                xy[0] = x;
                xy[1] = y;
                if (abs(d[0]) > 128 || abs(d[1]) > 60)
                    reset = 1;
            }
            layer->motion[slot].tick = layer->tick;
            layer->motion[slot].owner = entry->owner;
            layer->motion[slot].scene = entry->scene;
            if (reset)
                memset(layer->motion[slot].delta, 0, sizeof(layer->motion[slot].delta));
            return layer->motion[slot].delta;
        }
        slot = (slot + 1) % 1024;
    }
    return NULL;
}

static HD_STAGE hd_batch_stage(const HD_LAYER *layer, const HD_STYLE *entry)
{
    if (entry && entry->surface)
        return HD_MARKS;
    if (entry && (entry->fx || (entry->points && !entry->moon)))
        return HD_FOREGROUND;
    return layer->stage;
}

static void hd_layer_primitive(HD_LAYER *layer, const GpuDrawPrimitive *p, const HD_STYLE *entry, uint32 part, uint32 pass, uint32 stp)
{
    static const uint32 corners[] = {0, 1, 2, 1, 3, 2};
    hd_reserve(layer);
    /* gpu emits quads as ABC and BCD */
    uint32 base = p->count == 3 && part == 1 ? 1 : 0;
    uint32 style = entry ? entry->style : HD_CENTER;
    const HD_FX *fx = entry ? entry->fx : NULL;
    uint32 decal = fx || (entry && entry->points && p->count >= 3);
    sint32(*delta)[2] = hd_motion_delta(layer, entry, p);
    HD_STAGE stage = hd_batch_stage(layer, entry);
    HD_BATCH *batch = layer->count ? &layer->batches[layer->count - 1] : NULL;
    uint32 name = style >= HD_NAME ? style - HD_NAME + 1 : 0;
    if (!batch || batch->name != name || batch->stage != stage || (fx && batch->effects == FX_BATCH) || batch->decal != decal || batch->pass != pass || memcmp(batch->clip, p->clip, sizeof(batch->clip)))
    {
        batch = &layer->batches[layer->count++];
        *batch = (HD_BATCH){.name = name, .stage = stage, .first = layer->used, .pass = pass, .decal = decal};
        memcpy(batch->clip, p->clip, sizeof(batch->clip));
    }
    if (fx)
        batch->fx[batch->effects++] = fx;
    float nx = 0, ny = 0;
    if (p->count == 2)
    {
        float dx = (float)(p->vertex[1].x - p->vertex[0].x);
        float dy = (float)(p->vertex[1].y - p->vertex[0].y);
        float length = sqrtf(dx * dx + dy * dy);
        nx = length ? -dy * 0.5f / length : 0.5f;
        ny = length ? dx * 0.5f / length : 0.0f;
    }
    uint32 left = 255, top = 255, right = 0, bottom = 0;
    if (style == HD_FILTER && !p->texture_window)
    {
        for (uint32 j = 0; j < p->count; ++j)
        {
            uint32 u = p->vertex[j].u & 255, v = p->vertex[j].v & 255;
            if (u < left)
                left = u;
            if (u > right)
                right = u;
            if (v < top)
                top = v;
            if (v > bottom)
                bottom = v;
        }
    }
    for (uint32 i = 0; i < (p->count == 3 ? 3u : 6u); ++i)
    {
        uint32 corner = corners[i];
        const GpuDrawVertex *source = &p->vertex[p->count == 2 ? corner / 2 : corner];
        VID_VERTEX2D *v = &layer->vertices[layer->used++];
        *v = (VID_VERTEX2D){0};
        v->pos[2] = style == HD_LEFT || style == HD_COMPASS ? -1.0f : style == HD_RIGHT ? 1.0f : 0.0f;
        v->pos[3] = style == HD_FILL || style == HD_SKY;
        v->pos[0] = (float)source->x;
        v->pos[1] = (float)source->y;
        if (p->count == 2)
        {
            v->pos[0] += 0.5f + ((corner & 1) ? nx : -nx);
            v->pos[1] += 0.5f + ((corner & 1) ? ny : -ny);
        }
        v->uv[0] = (float)source->u;
        v->uv[1] = (float)source->v;
        v->alpha = hd_alpha(pass);
        v->color[0] = (uint8)(source->rgb >> 16);
        v->color[1] = (uint8)(source->rgb >> 8);
        v->color[2] = (uint8)source->rgb;
        v->tex[0] = p->page;
        v->tex[1] = p->clut;
        v->tex[2] = (uint16)p->flags;
        if (style == HD_COMPASS)
        {
            // retain the original HUD anchor and rotate the unrounded quad at presentation
            v->tex[2] |= 32768;
            v->pos[0] = layer->area.x + layer->area.w * 0.5f - 197;
            v->pos[1] = layer->area.y + layer->area.h * 0.5f - 76;
        }
        if (style == HD_SKY)
        {
            v->tex[2] |= 16384;
            v->color[0] = level_sky.r;
            v->color[1] = level_sky.g;
            v->color[2] = level_sky.b;
        }
        if (entry && entry->additive)
            v->tex[2] |= 4096;
        v->tex[3] = (uint16)stp;
        if (delta)
        {
            v->tex[2] |= 512;
            v->pos[2] = (float)delta[base + corner][0];
            v->pos[3] = (float)delta[base + corner][1];
        }
        if (fx)
            hd_effect_corner(v, fx, base + corner, fx->kind == FX_STREAK ? fx->orientation : 4, batch->effects - 1);
        else if (decal)
        {
            v->tex[2] |= 1024;
            uint32 j = base + corner;
            if (entry->moon)
            {
                v->tex[2] |= 8192;
                v->pos[0] = (entry->points[0].vx + entry->points[1].vx) * 0.5f;
                v->pos[1] = (entry->points[0].vy + entry->points[2].vy) * 0.5f;
                v->pos[2] = entry->points[0].vz;
                v->pos[3] = fabsf((float)entry->points[1].vx - entry->points[0].vx);
            }
            else
            {
                v->pos[0] = entry->points[j].vx;
                v->pos[1] = entry->points[j].vy;
                v->pos[2] = entry->points[j].vz;
            }
        }
        v->rect[0] = p->texture_window & 1023;
        v->rect[1] = (p->texture_window >> 10) & 1023;
        if (style == HD_FILTER && !p->texture_window)
        {
            v->tex[2] |= 256;
            v->rect[0] = (uint16)(left | top << 8);
            v->rect[1] = (uint16)((right - left) | (bottom - top) << 8);
        }
        ++batch->count;
    }
}

static void hd_observe(void *context, const GpuDrawPrimitive *p)
{
    HD_LAYER *layer = context;
    if (!p || p->count < 2 || p->count > 4)
        return;
    uint32 part;
    const void *source = gpu_draw_observer_source(&part);
    if (active_module)
    {
        HD_ACTORS *list = &hd.actors[hd.active];
        uintptr packet = (uintptr)source;
        for (uint32 i = 0; i < list->prop_count; ++i)
        {
            const HD_RIGID *item = &list->props[list->rigid[i]];
            if (packet >= item->start && packet < item->end)
                return;
        }
        for (uint32 i = 0; i < list->count; ++i)
        {
            const HD_BODY *body = &list->bodies[list->visible[i]];
            if (packet >= body->start && packet < body->end)
                return;
        }
    }
    const HD_STYLE *entry = hd_packet(source);
    if (entry && entry->additive)
    {
        /* fire and tracers add light without writing depth */
        hd_layer_primitive(layer, p, entry, part, HD_ADD, 0);
        return;
    }
    uint32 blend = p->flags & GPU_DRAW_BLEND;
    uint32 mixed = blend && (p->flags & GPU_DRAW_TEXTURE);
    if (mixed)
        hd_layer_primitive(layer, p, entry, part, HD_SOLID, 1);
    hd_layer_primitive(layer, p, entry, part, blend ? 1 + ((p->page >> 5) & 3) : HD_SOLID, mixed ? 2 : 0);
}

static void hd_tag(void *context, const uint32 *tag)
{
    HD_LAYER *layer = context;
    if (tag == &level_disp.tables[!level_disp.front_idx][0][509])
        layer->stage = HD_FOREGROUND;
}

static const uint16 *original_texture(const void *packet)
{
    for (uint32 i = 0; i < 4; ++i)
    {
        const HD_PARTNER *model = &partners[i];
        if ((uintptr)packet - (uintptr)model->packets < model->capacity * sizeof(*model->packets))
            return model->atlas;
    }
    return NULL;
}

static void original_table(uint32 *table)
{
    if (lan_coop())
        gpu_set_linked_texture_source(original_texture);
    DrawOTag(table);
    if (lan_coop())
        gpu_set_linked_texture_source(NULL);
}

void hd_replay_pause(void)
{
    if (hd.selected)
        return;
    for (uint32 i = 0; i < 2 && hd.replay[i]; ++i)
    {
        PutDrawEnv(&hd.replay_draw[i]);
        original_table(hd.replay[i]);
    }
}

void hd_ordering_table(uint32 *table, const DRAWENV *draw, uint32 index)
{
    hd.awaiting_scene = 0;
    if (!hd.selected)
    {
        hd.replay[index] = table;
        hd.replay_draw[index] = *draw;
        original_table(table);
        return;
    }
    HD_LAYER *layer = &hd.layer[index];
    ++layer->tick;
    layer->area = draw->clip;
    layer->count = layer->used = 0;
    layer->stage = active_module == 1 ? HD_BACKGROUND : HD_FOREGROUND;
    hd.count = index + 1;
    gpu_set_draw_observer(hd_observe, layer);
    if (active_module == 1)
        gpu_set_linked_tag_observer(hd_tag, layer);
    DrawOTag(table);
    gpu_set_linked_tag_observer(NULL, NULL);
    gpu_set_draw_observer(NULL, NULL);
    memset(styles, 0, sizeof(styles));
    if (layer->used)
        vid_mesh_commit_range(layer->mesh, 0, layer->used);
    /* the sky replaces the black BSD clear at the horizon */
    const uint8 sky[] = {level_sky.r, level_sky.g, level_sky.b};
    uint32 gradient = active_module == 1 && (level_scene.lighting.sky_r || level_scene.lighting.sky_g || level_scene.lighting.sky_b);
    hd.flash = gradient && level_parameters.mission == 2 && level_parameters.stage == 3 ? level_sky.brightness / 255.0f : 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        float background = active_module ? level_scene.lighting.background[i] / 255.0f : 0.0f;
        hd.clear[i] = gradient ? 0.5f * (hd.flash + sky[i] / 255.0f) : background;
        hd.fog[index][i] = hd.clear[i];
    }
    memset(hd.point[index], 0, sizeof(hd.point[index]));
    if (hd.regions_in_view[index] && actors.light && terrain.radius_sq)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            uint32 fixed = actors.detached_light ? actors.light_pos.axis[i] : registered_actor_slot(actors.light)->motion.pos.axis[i];
            hd.point[index][0][i] = (float)(sint32)fixed / 65536.0f;
            hd.point[index][1][i] = (float)terrain.light_rgb[i];
        }
        hd.point[index][0][3] = 1.0f / terrain.radius_sq;
    }
    hd.color_count[index] = level_scene.lighting.count;
    for (uint32 i = 0; i < 40; ++i)
    {
        hd.colors[index][i] = level_scene.lighting.colors[i].color;
    }
    hd.fog[index][3] = (float)(uint16)level_scene.lighting.fog_depth;
}

static void hd_layer_draw(const HD_LAYER *layer, VID_RECT viewport, HD_STAGE stage)
{
    const PSX_RECT *area = &layer->area;
    float aspect = (float)viewport.w / viewport.h;
    float target = (4.0f / 3.0f) * (online_playing() ? 1 : hd.count);
    float params[VID_UNIFORM_VECTORS * 4] = {(float)area->x, (float)area->y, (float)area->w, (float)area->h};
    const HD_CAMERA *camera = hd_camera((uint32)(layer - hd.layer));
    if (camera && camera->far_depth > 1.0f)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            memcpy(params + 12 + i * 4, camera->view.m[i], sizeof(camera->view.m[i]));
            params[15 + i * 4] = camera->view.t[i];
        }
        params[24] = camera->projection * target / (256.0f * aspect);
        params[25] = -2.0f * camera->projection / (area->h * (online_playing() ? hd.count : 1));
        params[26] = (camera->far_depth + 1.0f) / (camera->far_depth - 1.0f);
        params[28] = camera->projection;
        params[30] = hd.flash;
        memcpy(params + 32, hd.fog[layer - hd.layer], sizeof(hd.fog[0]));
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            const float *row = camera->view.m[axis];
            params[36 + axis] = 1.0f / sqrtf(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]);
        }
        params[27] = -2.0f * camera->far_depth / (camera->far_depth - 1.0f);
    }
    params[11] = 1.0f - hd.phase;
    params[10] = hd.brightness;
    params[8] = aspect > target ? target / aspect : 1.0f;
    params[9] = aspect < target ? aspect / target : 1.0f;
    for (uint32 i = 0; i < layer->count; ++i)
    {
        const HD_BATCH *batch = &layer->batches[i];
        if (batch->stage != stage)
            continue;
        for (uint32 k = 0; k < 4; ++k)
        {
            params[4 + k] = (float)batch->clip[k];
        }
        params[0] = (float)area->x;
        params[1] = (float)area->y;
        if (batch->name)
        {
            uint32 slot = batch->name - 1;
            if (!camera || !online_playing() || !online_present(slot) || !actors.players[slot])
                continue;
            const ACTOR_SLOT *a = registered_actor_slot(actors.players[slot]);
            if (!a->health)
                continue;
            // project the label with the same interpolated view and lens as the body
            float q[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                q[axis] = camera->view.t[axis];
                for (uint32 k = 0; k < 3; ++k)
                {
                    float pos = hd_mix((sint32)a->motion.frame_pos.axis[k], (sint32)a->motion.pos.axis[k], hd.phase);
                    if (k == 1)
                        pos -= a->col_height + (58u << 16);
                    q[axis] += camera->view.m[axis][k] * pos / 65536.0f;
                }
            }
            if (q[2] <= 1 || q[2] > camera->far_depth)
                continue;
            float x = q[0] * camera->projection * (4.0f / 3.0f) * hd.count / (256.0f * aspect * q[2]);
            float y = q[1] * camera->projection * 2 / (area->h * q[2]);
            params[0] += 256 - area->w * (1 + x / params[8]) * 0.5f;
            params[1] += 32 - area->h * (1 + y / params[9]) * 0.5f;
        }
        params[39] = (float)batch->pass;
        for (uint32 n = 0; n < batch->effects; ++n)
        {
            const HD_FX *fx = batch->fx[n];
            float *pose = params + 40 + 8 * n;
            for (uint32 k = 0; k < 4; ++k)
            {
                pose[k] = hd_mix(fx->previous.a[k], fx->current.a[k], hd.phase);
                pose[k + 4] = hd_mix(fx->previous.b[k], fx->current.b[k], hd.phase);
            }
            if (fx->kind == FX_SMOKE)
            {
                float turn = remainderf(fx->current.a[3] - fx->previous.a[3], 4096.0f * RAD12);
                float angle = fx->previous.a[3] + turn * hd.phase;
                pose[6] = cosf(angle);
                pose[7] = sinf(angle);
            }
            else if (fx->kind == FX_DEBRIS)
            {
                QUATF a, b, q;
                memcpy(a.v, fx->previous.b, sizeof(a.v));
                memcpy(b.v, fx->current.b, sizeof(b.v));
                SlerpQuatf(&a, &b, hd.phase, &q);
                memcpy(pose + 4, q.v, sizeof(q.v));
            }
        }
        vid_uniforms(params, 10 + batch->effects * 2);
        vid_pass(batch->decal ? hd.decal.pass[batch->pass] : hd.ui.pass[batch->pass]);
        if (!vid_submit(layer->mesh, NULL, batch->first, batch->count))
            runtime_error("HD layer submission failed", i);
    }
}

void hd_select(void)
{
    hd.brightness = 1.0f;
    uint32 selected = xport_hd != 0;
    if (hd.selected != selected)
    {
        hd_reset_views();
        hd_freeze_views();
        hd.count = 0;
        hd.selected = selected;
    }
    gpu_set_raster(!selected);
}

void hd_start_view(uint32 index)
{
    hd.weapon_owner = 0;
    hd.active = index;
    hd.actors[index].prop_count = 0;
    hd.actors[index].count = 0;
    ++hd.actors[index].frame;
    hd.regions_in_view[index] = 0;
}

uint32 hd_fade_scene(uint32 brightness)
{
    if (!hd.selected || !hd.count || !views[0].valid)
        return 0;
    hd.brightness = (float)brightness / 128.0f;
    return 1;
}

static void hd_draw_stars(uint32 index, VID_RECT viewport)
{
    const HD_CAMERA *camera = hd_camera(index);
    if (!camera || !level_scene.lighting.star_bias || !active_module)
        return;

    enum
    {
        STAR_COUNT = 255 * 3
    };

    if (!hd.stars)
    {
        hd.stars = vid_mesh_create_2d(STAR_COUNT * 6);
        if (!hd.stars)
            runtime_error("HD star mesh allocation failed", 0);
        VID_VERTEX2D *vertices = vid_mesh_data_2d(hd.stars);
        static const uint8 corners[] = {0, 1, 2, 1, 3, 2};
        for (uint32 i = 0; i < STAR_COUNT; ++i)
        {
            /* keep the original directions and fill the gaps with dimmer stars */
            const SVECTOR *star = &level_sky.stars[i % 255];
            uint32 seed = (i + 1) * 2654435761u;
            float angle = i < 255 ? 0.0f : (seed >> 16) * 0.0000958738f;
            float c = cosf(angle), s = sinf(angle);
            float lum = (float)((seed >> 8) & 255) / 255.0f;
            float tint = (float)(seed & 255) / 255.0f;
            for (uint32 j = 0; j < 6; ++j)
            {
                VID_VERTEX2D *v = vertices++;
                *v = (VID_VERTEX2D){0};
                v->pos[0] = (star->vx * c - star->vz * s) / 28671.0f;
                v->pos[1] = star->vy / 28671.0f;
                v->pos[2] = (star->vx * s + star->vz * c) / 28671.0f;
                v->pos[3] = i < 255 ? 0.48f + 0.52f * lum : 0.2f + 0.32f * lum;
                v->uv[0] = corners[j] & 1 ? 1.0f : -1.0f;
                v->uv[1] = corners[j] & 2 ? 1.0f : -1.0f;
                v->color[0] = (uint8)(185 + 70 * tint);
                v->color[1] = (uint8)(211 + 26 * tint);
                v->color[2] = (uint8)(255 - 40 * tint);
            }
        }
        vid_mesh_commit(hd.stars);
    }
    float params[5][4] = {0};
    for (uint32 i = 0; i < 3; ++i)
        memcpy(params[i], camera->view.m[i], sizeof(camera->view.m[i]));
    float scale = fmaxf(0.85f, viewport.h * hd.count / 900.0f);
    params[3][0] = camera->projection * (4.0f / 3.0f) * hd.count * viewport.h / (256.0f * viewport.w);
    params[3][1] = -2.0f * camera->projection / hd.layer[index].area.h;
    params[3][2] = 2.0f * scale / viewport.w;
    params[3][3] = 2.0f * scale / viewport.h;
    const float step_seconds = (float)((double)FIELDS_PER_STEP * FIELD_RATE_DENOMINATOR / FIELD_RATE_NUMERATOR);
    params[4][0] = (level_timing.ticks + hd.phase) * step_seconds;
    params[4][1] = hd.brightness;
    vid_uniforms(&params[0][0], 5);
    vid_pass(hd.sky.pass[HD_ADD]);
    if (!vid_submit(hd.stars, NULL, 0, STAR_COUNT * 6))
        runtime_error("HD sky submission failed", index);
}

uint32 hd_present(void)
{
    /* never scan out texture uploads between scene lifetimes */
    if (hd.awaiting_scene)
        return 1;
    if (!hd.selected)
        return 0;
    sint32 w, h;
    vid_resize(&w, &h);
    if (w <= 0 || h <= 0 || !hd.count)
        return 1;
    hd_upload();
    hd_draw_shadows();
    if (!vid_begin(hd.clear[0] * hd.brightness, hd.clear[1] * hd.brightness, hd.clear[2] * hd.brightness))
        runtime_error("Cannot begin HD frame", 0);
    for (uint32 i = 0; i < hd.count; ++i)
    {
        sint32 top = i ? h / 2 : 0;
        VID_RECT viewport = {0, top, w, i + 1 < hd.count ? h / 2 : h - top};
#if USE_NET
        if (online_playing() && hd.count == 2)
        {
            if (i != (online_slot() & 1))
                continue;
            viewport = (VID_RECT){0, 0, w, h};
        }
#endif
        HD_LAYER *layer = &hd.layer[i];
        if (!viewport.h || !layer->area.h || !layer->area.w)
            continue;
        vid_viewport(viewport);
        hd_layer_draw(layer, viewport, HD_BACKGROUND);
        hd_draw_stars(i, viewport);
        hd_draw_world(i, viewport);
        /* surface marks test world depth before smoke and fire blend over them */
        hd_layer_draw(layer, viewport, HD_MARKS);
        hd_layer_draw(layer, viewport, HD_FOREGROUND);
    }
    if (!vid_end())
        runtime_error("Cannot present HD frame", 0);
    return 1;
}
