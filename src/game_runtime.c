#include "game_draft_signatures.h"
#include "game_shell_signatures.h"
#include "batch.h"
#include "game_level_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_spu.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

const uint32 xport_cd_ready_callback_address = 0x800D0A78u;
const uint32 xport_cd_sync_callback_address = 0x800D0A74u;
const uint32 xport_spu_register_pointer_address = 0x800302BCu;
const uint32 xport_cd_status_address = 0x800345ECu;
/* TODO CdControlB is unavailable for this LIBDS image and must not be dispatched */
const uint32 xport_cd_setloc_table_address = 0u;

static uint32 dma_pending;
static uint32 files_ready;
static sint32 file_read_status;
static void (*file_read_callback)(void);
static uint32 file_read_pending;
static uint32 overlay_kind;
static uint32 overlay_entry_bytes;
static uint32 overlay_entry_pending;
static uint32 resident_image_base;
static uint32 resident_image_bytes;
static uint32 initialized_screens[64];

typedef struct {
    uint32 data, bytes, allocation, flags, streaming;
} TspResourceSpan;

static TspResourceSpan tsp_resources[2][4];

uint32 native_music_enabled(void)
{
    const char *setting = getenv("MOH_NATIVE_MUSIC");
    /* TODO Connect native ADPCM streaming before enabling music by default */
    return setting && strcmp(setting, "1") == 0;
}

uint32 native_screen_initialized(uint32 screen)
{
    uint32 index;
    for (index = 0u; index < 64u; ++index)
        if (initialized_screens[index] == screen) return 1u;
    return 0u;
}

void native_note_screen_initialized(uint32 screen)
{
    uint32 index;
    if (native_screen_initialized(screen)) return;
    for (index = 0u; index < 64u; ++index)
        if (!initialized_screens[index]) { initialized_screens[index] = screen; return; }
    abort();
}

void native_forget_screen(uint32 screen)
{
    uint32 index;
    for (index = 0u; index < 64u; ++index)
        if (initialized_screens[index] == screen) initialized_screens[index] = 0u;
}



__declspec(noreturn) static void runtime_error(const char *operation, uint32 address)
{
    char message[256];
    snprintf(message, sizeof(message), "%s at 0x%08X", operation, (unsigned int)address);
    fprintf(stderr, "%s\n", message);
    xport_message_error("Medal Of Honor: incomplete native runtime", message);
    abort();
}

void draft_fail_fast(const char *operation, uint32 address)
{
    runtime_error(operation, address);
}

void spu_get_voice_volume_guest(uint32 voice, uint32 left, uint32 right)
{
    uint32 raw_left, raw_right;
    if (voice >= 24u)
        xport_unimplemented_failfast();
    if (!spu_mmio_read(NULL, 0x1F801C00u + voice * 16u, 2u, &raw_left))
        xport_unimplemented_failfast();
    if (!spu_mmio_read(NULL, 0x1F801C02u + voice * 16u, 2u, &raw_right))
        xport_unimplemented_failfast();
    if (raw_left >= 0x4000u) raw_left -= 0x8000u;
    if (raw_right >= 0x4000u) raw_right -= 0x8000u;
    w_u16(left, raw_left);
    w_u16(right, raw_right);
}

void spu_voice_adsr_native(sint32 voice, uint16 attack, uint16 decay, uint16 sustain, uint16 release, uint16 level, sint32 attack_mode, sint32 sustain_mode, sint32 release_mode)
{
    SpuVoiceAttr attributes = {0};
    if (voice < 0 || voice >= 24)
        xport_unimplemented_failfast();
    attributes.voice = 1u << voice;
    attributes.mask = SPU_VOICE_ADSR_AR | SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SR |
        SPU_VOICE_ADSR_RR | SPU_VOICE_ADSR_SL | SPU_VOICE_ADSR_AMODE |
        SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_RMODE;
    attributes.ar = attack & 0x7Fu;
    attributes.dr = decay & 0xFu;
    attributes.sr = sustain & 0x7Fu;
    attributes.rr = release & 0x1Fu;
    attributes.sl = level & 0xFu;
    attributes.a_mode = attack_mode;
    attributes.s_mode = sustain_mode;
    attributes.r_mode = release_mode;
    spu_mmio_initialize();
    SpuSetVoiceAttr(&attributes);
}

static void spu_level_irq_callback_native(void)
{
    if (overlay_kind != 1u)
        runtime_error("Inactive SPU callback overlay", 0x8008A7B8u);
    level_sub_8008A7B8();
}

static void spu_level2p_irq_callback_native(void)
{
    if (overlay_kind != 2u)
        runtime_error("Inactive SPU callback overlay", 0x80089268u);
    level2p_sub_80089268();
}

typedef struct
{
    uint32 guest;
    uint32 image;
    PsxInterruptCallback callback;
} SPU_IRQ_CALLBACK_BINDING;

static const SPU_IRQ_CALLBACK_BINDING spu_irq_callback_bindings[] = {
    {0x8008A7B8u, 1u, spu_level_irq_callback_native},
    {0x80089268u, 2u, spu_level2p_irq_callback_native}
};

static uint32 spu_callback_image_kind_native(const char *image)
{
    uint32 kind;
    if (!image) {
        if (overlay_kind > 2u)
            runtime_error("Unknown active SPU callback overlay", overlay_kind);
        return overlay_kind;
    }
    if (!strcmp(image, "LEVEL.BIN")) kind = 1u;
    else if (!strcmp(image, "LEVEL2P.BIN")) kind = 2u;
    else runtime_error("Unknown SPU callback image", 0u);
    if (kind != overlay_kind)
        runtime_error("Inactive SPU callback image", kind);
    return kind;
}

uint32 spu_irq_callback_image_guest(uint32 callback, const char *image)
{
    uint32 kind = spu_callback_image_kind_native(image);
    uint32 index;
    PsxInterruptCallback next = NULL, previous;
    if (callback) {
        for (index = 0u; index < sizeof(spu_irq_callback_bindings) / sizeof(spu_irq_callback_bindings[0]); ++index) {
            const SPU_IRQ_CALLBACK_BINDING *binding = &spu_irq_callback_bindings[index];
            if (binding->guest == callback && binding->image == kind) {
                next = binding->callback;
                break;
            }
        }
        if (!next)
            runtime_error("Unknown guest SPU IRQ callback profile", callback);
    }
    previous = InterruptCallback(9, next);
    if (!previous) return 0u;
    for (index = 0u; index < sizeof(spu_irq_callback_bindings) / sizeof(spu_irq_callback_bindings[0]); ++index) {
        const SPU_IRQ_CALLBACK_BINDING *binding = &spu_irq_callback_bindings[index];
        if (binding->callback == previous)
            return binding->guest;
    }
    InterruptCallback(9, previous);
    runtime_error("Unknown previous native SPU IRQ callback", callback);
}

uint32 sdk_fixunssfsi_bits(uint32 value)
{
    if (value & 0x80000000)
        _err_math(0x21, 0x14);
    if ((value & 0x7FFFFFFF) >= 0x4F800000) {
        _err_math(0x22, 0x14);
        return 0xFFFFFFFF;
    }
    return (uint32)(sint64)psx_float_value(value);
}

uint32 sdk_divsf3_bits(uint32 left, uint32 right)
{
    return psx_float_bits(__divsf3(psx_float_value(left), psx_float_value(right)));
}

sint32 sdk_ltsf2_bits(uint32 left, uint32 right)
{
    return -__gtdf2PSX((uint64)right << 32, (uint64)left << 32);
}

sint32 sdk_gtsf2_bits(uint32 left, uint32 right)
{
    return __gtdf2PSX((uint64)left << 32, (uint64)right << 32);
}

sint32 sdk_lesf2_bits(uint32 left, uint32 right)
{
    return __gtdf2PSX((uint64)left << 32, (uint64)right << 32);
}

sint32 sdk_gesf2_bits(uint32 left, uint32 right)
{
    return -__gtdf2PSX((uint64)right << 32, (uint64)left << 32);
}

uint32 sdk_floatsisf_bits(sint32 value)
{
    return psx_float_bits(__floatsisf(value));
}

const uint8 *cd_command_parameter_native(uint8 command, uint32 parameters)
{
    uint32 count, bytes;
    const uint8 *view;
    if (command >= 32u)
        runtime_error("Unsupported CD parameter command", command);
    switch (command) {
    case 2u: count = 3u; bytes = 4u; break;
    case 13u: count = 2u; bytes = 2u; break;
    case 14u: case 18u: case 20u: count = 1u; bytes = 1u; break;
    default: count = 0u; bytes = 0u; break;
    }
    if (r_u32(0x80035288u + (uint32)command * 4u) != count)
        runtime_error("Unsupported CD parameter count profile", command);
    if (!parameters || !bytes) return NULL;
    view = psx_addr(parameters, bytes);
    if (!view)
        runtime_error("Invalid CD command parameter span", parameters);
    return view;
}

sint32 bios_write_guest_native(sint32 descriptor, uint32 buffer, sint32 bytes)
{
    const void *view;
    if (descriptor != 1 || bytes <= 0)
        runtime_error("Unsupported BIOS diagnostic write profile", buffer);
    view = psx_addr(buffer, (uint32)bytes);
    if (!view)
        runtime_error("Invalid BIOS diagnostic buffer", buffer);
    return writePSX(descriptor, view, (uint32)bytes);
}

void bios_exit_native(sint32 status)
{
    runtime_error("Unimplemented BIOS game-context exit", (uint32)status);
}

uint32 bsp_require_native_resource(uint32 root, uint32 pending_capacity, uint32 output)
{
    typedef struct { uint32 node, edge; } GraphFrame;
    static const uint32 child_offsets[3] = {24, 32, 28};
    uint32 data, bytes, stop, end_offset, end, cursor, size, child, edge;
    uint32 words, nodes = 0, depth, index;
    uint8 *marks = NULL;
    GraphFrame *work = NULL, *frame;
    const char *error = "Invalid live BSP node layout";
    if (!tsp_resource_span_native(root, &data, &bytes))
        runtime_error("BSP root has no live TSP resource", root);
    if (overlay_kind == 1 && output == 0x800AA1A0 && pending_capacity == 32)
        stop = 0x800AB140;
    else if (overlay_kind == 2 && output == 0x800A94E4 &&
        (pending_capacity == 32 || pending_capacity == 49))
        stop = 0x800AA484;
    else
        runtime_error("Invalid BSP output profile", output);
    /* enforce a native stop-before-control policy, not an inferred original array extent */
    if (data < stop + 4 && output - 4 < data + bytes)
        runtime_error("BSP resource aliases visibility output or control", data);
    if (bytes < 64 || root - data < 64 || r_u32(data + 8) != root - data)
        runtime_error("Invalid BSP root header", root);
    end_offset = r_u32(data + 16);
    if (end_offset > bytes || (end_offset & 3) || end_offset <= root - data)
        runtime_error("Invalid BSP node region", root);
    end = data + end_offset;
    words = (end - root) / 4;
    marks = (uint8 *)calloc(words, sizeof(*marks));
    if (!marks) runtime_error("BSP admission allocation failed", root);
    cursor = root;
    while (cursor < end) {
        if (end - cursor < 16 || r_s32(cursor + 12) < 0) goto invalid;
        size = r_u32(cursor + 12) ? 28 : 36;
        if (end - cursor < size) goto invalid;
        marks[(cursor - root) / 4] = 1;
        ++nodes;
        cursor += size;
    }
    cursor = root;
    error = "Invalid live BSP child target";
    while (cursor < end) {
        if (!r_u32(cursor + 12)) {
            for (edge = 0; edge < 3; ++edge) {
                child = r_u32(cursor + child_offsets[edge]);
                if (!child) continue;
                if (child < root || child >= end || (child & 3) ||
                    !marks[(child - root) / 4]) goto invalid;
            }
            cursor += 36;
        } else cursor += 28;
    }
    work = (GraphFrame *)malloc(nodes * sizeof(*work));
    error = "BSP admission allocation failed";
    if (!work) goto invalid;
    depth = 1;
    work[0].node = root;
    work[0].edge = 0;
    marks[0] = 2;
    error = "Cyclic live BSP topology";
    while (depth) {
        frame = &work[depth - 1];
        index = (frame->node - root) / 4;
        if (r_u32(frame->node + 12) || frame->edge == 3) {
            marks[index] = 3;
            --depth;
            continue;
        }
        child = r_u32(frame->node + child_offsets[frame->edge++]);
        if (!child) continue;
        index = (child - root) / 4;
        if (marks[index] == 2) goto invalid;
        if (marks[index] == 3) continue;
        marks[index] = 2;
        work[depth].node = child;
        work[depth].edge = 0;
        ++depth;
    }
    free(work);
    free(marks);
    return (stop - output) / 4;
invalid:
    free(work);
    free(marks);
    runtime_error(error, root);
}

uint32 callback_driver_guest_handle_native(PsxCallbackDriver *driver)
{

    runtime_error("Unavailable SDK/ABI boundary: callback_driver_guest_handle_native", 0u);
}

CdlCB cd_callback_image_native(uint32 callback, const char *image)
{

    runtime_error("Unavailable SDK/ABI boundary: cd_callback_image_native", 0u);
}

uint32 dma_callback_image_guest(uint32 channel, uint32 callback, const char *image)
{
    if (channel >= 7)
        runtime_error("Invalid native DMA callback channel", channel);
    if (image && strcmp(image, "SLUS_009.74"))
        runtime_error("Unmapped DMA callback image", callback);
    if (callback)
        runtime_error("Unmapped numeric DMA callback", callback);
    if (psx_dma_callback_native(channel))
        runtime_error("Unmapped previous native DMA callback", channel);
    DMACallback(channel, NULL);
    return 0;
}

void dma_require_native_callback_profile(void)
{
    runtime_error("Unavailable SDK/ABI boundary: dma_require_native_callback_profile", 0u);
}

void dma_require_native_irq_profile(void)
{
    runtime_error("Unavailable SDK/ABI boundary: dma_require_native_irq_profile", 0u);
}

void ds_read_break_native(uint32 mode)
{

    if (file_read_status > 0)
        runtime_error("Cannot cancel reentrant native file I/O", 0u);
    file_read_pending = 0u;
}

void ds_read_recovery_mode_native(uint32 enabled)
{

    runtime_error("Unavailable SDK/ABI boundary: ds_read_recovery_mode_native", 0u);
}

void ds_ready_callback_guest_native(uint32 callback, uint8 status, uint32 result, uint32 sector_words)
{

    runtime_error("Unavailable SDK/ABI boundary: ds_ready_callback_guest_native", 0u);
}

void ds_require_native_callback_profile(void)
{
    runtime_error("Unavailable SDK/ABI boundary: ds_require_native_callback_profile", 0u);
}

sint32 font_print_route_native(uint32 selector_or_format, uint32 arguments, uint32 *format, uint32 *values)
{

    runtime_error("Unavailable SDK/ABI boundary: font_print_route_native", 0u);
}

typedef struct
{
    uint32 count, next;
    PsxFormatArgumentKind kinds[3];
    PsxFormatArgument values[3];
} FORMAT_ARGUMENTS;

static sint32 format_read_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    FORMAT_ARGUMENTS *arguments = context;
    if (arguments->next >= arguments->count || arguments->kinds[arguments->next] != kind)
        return 0;
    *argument = arguments->values[arguments->next++];
    return 1;
}

static void format_require_guest_format_span(uint32 format, uint32 format_bytes)
{
    uint32 index;
    for (index = 0u; index < format_bytes; ++index)
        if (!r_u8(format + index)) return;
    runtime_error("Unterminated guest format span", format);
}

void format_guest_string_native(char *destination, uint32 capacity, uint32 format, uint32 defaults, uint32 guest_string)
{
    FORMAT_ARGUMENTS arguments = {0};
    arguments.count = 1u;
    arguments.kinds[0] = PSX_FORMAT_STRING_REFERENCE;
    arguments.values[0].reference = xport_guest_ref(guest_string);
    psx_format_arguments_bounded(xport_host_ref(destination), capacity,
        xport_guest_ref(format), xport_guest_ref(defaults), format_read_argument, &arguments);
}

void format_indexed_path_native(char *destination, uint32 capacity, uint32 format, uint32 defaults, const char *prefix, uint32 prefix_bytes, sint32 chapter, sint32 page)
{
    FORMAT_ARGUMENTS arguments = {0};
    const char *expected;
    uint32 index;
    if (!prefix || !prefix_bytes || memchr(prefix, 0, prefix_bytes) != prefix + prefix_bytes - 1u)
        runtime_error("Invalid initialized path prefix span", prefix_bytes);
    switch (format) {
    case 0x8003B6B4u: expected = "data\\scr3\\%s\\%d\\%d.rsc"; break;
    case 0x8003B6CCu: expected = "%s\\%d\\%d\\l.tim"; break;
    case 0x8003B6DCu: expected = "%s\\%d\\%d\\r.tim"; break;
    case 0x8003B6ECu: expected = "%s\\%d\\%d\\s.tim"; break;
    default: runtime_error("Unknown indexed path format", format);
    }
    for (index = 0u; ; ++index) {
        if (r_u8(format + index) != (uint8)expected[index])
            runtime_error("Changed indexed path format", format);
        if (!expected[index]) break;
    }
    if (r_u32(defaults) & 4u)
        runtime_error("Length-prefixed native path string is unavailable", format);
    arguments.count = 3u;
    arguments.kinds[0] = PSX_FORMAT_STRING_REFERENCE;
    arguments.values[0].reference = xport_host_ref((void *)prefix);
    arguments.kinds[1] = PSX_FORMAT_SIGNED_WORD;
    arguments.values[1].value = (uint32)chapter;
    arguments.kinds[2] = PSX_FORMAT_SIGNED_WORD;
    arguments.values[2].value = (uint32)page;
    psx_format_arguments_bounded(xport_host_ref(destination), capacity,
        xport_guest_ref(format), xport_guest_ref(defaults), format_read_argument, &arguments);
}

void format_integer_native(char *destination, uint32 capacity, uint32 format, uint32 defaults, sint32 value)
{
    FORMAT_ARGUMENTS arguments = {0};
    arguments.count = 1u;
    arguments.kinds[0] = PSX_FORMAT_SIGNED_WORD;
    arguments.values[0].value = (uint32)value;
    psx_format_arguments_bounded(xport_host_ref(destination), capacity,
        xport_guest_ref(format), xport_guest_ref(defaults), format_read_argument, &arguments);
}

uint32 format_no_arguments_native(char *destination, uint32 capacity, uint32 format, uint32 defaults)
{
    return psx_format_arguments_bounded(xport_host_ref(destination), capacity,
        xport_guest_ref(format), xport_guest_ref(defaults), NULL, NULL);
}

const GpuPsyqSubmit *gpu_queue_profile_native(void)
{
    runtime_error("Unavailable SDK/ABI boundary: gpu_queue_profile_native", 0u);
}

void gpu_require_native_reset_profile(void)
{
    runtime_error("Unavailable SDK/ABI boundary: gpu_require_native_reset_profile", 0u);
}

void gpu_submit_linked_guest_native(uint32 source)
{
    uint32 address = source & 0xFFFFFFu;
    uint32 nodes = 0, tag, bytes;
    uint32 *head;
    if (psx_dma_callback_native(2))
        runtime_error("Unsupported queued GPU DMA callback profile", source);
    if ((address & 3u) || address > 0x200000u - 4u)
        runtime_error("Invalid guest GPU linked-list head", source);
    head = (uint32 *)psx_addr(address, 4);
    if (!head) runtime_error("Unmapped guest GPU linked-list head", source);
    while (address != 0xFFFFFFu) {
        if ((address & 3u) || address > 0x200000u - 4u || nodes++ >= 65536u)
            runtime_error("Invalid or cyclic guest GPU linked list", address);
        tag = r_u32(address);
        bytes = ((tag >> 24) + 1u) * 4u;
        if (bytes > 0x200000u - address || !psx_addr(address, bytes))
            runtime_error("Unmapped guest GPU packet extent", address);
        address = tag & 0xFFFFFFu;
    }
    DrawOTag(head);
    if (gpu_linked_submit_failed() || gpu_transfer_observation_failed())
        runtime_error("Native GPU linked submission failed", source);
}

const GpuPsyqTimeout *gpu_timeout_profile_native(void)
{
    runtime_error("Unavailable SDK/ABI boundary: gpu_timeout_profile_native", 0u);
}

void gpu_timeout_recover_native(void)
{
    runtime_error("Unavailable SDK/ABI boundary: gpu_timeout_recover_native", 0u);
}

uint32 irq_callback_image_guest(uint32 index, uint32 callback, const char *image)
{
    PsxInterruptCallback next = NULL, previous;
#if !defined(XPORT_NATIVE_CALLBACK_BOOTSTRAP) || !XPORT_NATIVE_CALLBACK_BOOTSTRAP
    runtime_error("IRQ callback requires native bootstrap profile", index);
#endif
    if (!psx_callback_driver.initialized)
        runtime_error("IRQ callback driver is not initialized", index);
    if (index >= 11u)
        runtime_error("Invalid native IRQ callback index", index);
    if (image && strcmp(image, "SLUS_009.74"))
        (void)spu_callback_image_kind_native(image);
    if (index == 9u)
        return spu_irq_callback_image_guest(callback,
            image && !strcmp(image, "SLUS_009.74") ? NULL : image);
    if (callback) {
        if (index == 0u && callback == 0x800223E8u)
            next = trapIntrVSync;
        else if (index == 3u && callback == 0x80026754u)
            next = sub_80026754;
        else
            runtime_error("Unknown guest IRQ callback profile", callback);
    }
    previous = InterruptCallback(index, next);
    if (!previous) return 0u;
    if (previous == trapIntrVSync) return 0x800223E8u;
    if (previous == sub_80026754) return 0x80026754u;
    InterruptCallback(index, previous);
    runtime_error("Unknown previous native IRQ callback", callback);
}

uint32 memcpy_guest(uint32 destination, uint32 source, sint32 bytes)
{
    uintptr output, input, distance;
    uint32 count;
    if (!destination) return 0u;
    if (bytes <= 0) return destination;
    count = bytes;
    output = (uintptr)psx_addr(destination, count);
    input = (uintptr)psx_addr(source, count);
    distance = output > input ? output - input : input - output;
    if (destination >= source && output != input && distance < count)
        runtime_error("Unsupported forward memcpy overlap", destination);
    (void)memmovePSX(destination, source, bytes);
    return destination;
}

void message_callback_native_view(uint32 callback, void *view, uint32 handlers, uint32 handler_id, uint32 peer_overlay)
{
    if (peer_overlay > 1u || overlay_kind != peer_overlay + 1u)
        runtime_error("Native message callback belongs to an inactive overlay", callback);
    if (!peer_overlay) {
        switch (callback) {
        case 0x80069A74u: sub_80069A74(); return;
        case 0x80069ACCu: sub_80069ACC(); return;
        case 0x80069CC4u: sub_80069CC4(); return;
        case 0x80069D04u: sub_80069D04(); return;
        case 0x80069D5Cu: sub_80069D5C(); return;
        case 0x80069DECu: sub_80069DEC(); return;
        case 0x80069E44u: sub_80069E44(); return;
        case 0x80069E84u: sub_80069E84(); return;
        case 0x80069EC4u: sub_80069EC4(); return;
        case 0x80069F2Cu: sub_80069F2C(); return;
        case 0x80069F6Cu: sub_80069F6C(); return;
        case 0x8006A038u: sub_8006A038(); return;
        case 0x8006A0C8u: sub_8006A0C8(); return;
        }
    } else {
        /* these callbacks never read, forward or retain their first argument */
        switch (callback) {
        case 0x80064BB8u: sub_80064BB8(0u, handlers, handler_id); return;
        case 0x80064C10u: sub_80064C10(0u, handlers, handler_id); return;
        case 0x80064E08u: sub_80064E08(0u, handlers, handler_id); return;
        case 0x80064E48u: sub_80064E48(0u, handlers, handler_id); return;
        case 0x80064EA0u: sub_80064EA0(0u, handlers, handler_id); return;
        case 0x80064F30u: sub_80064F30(0u, handlers, handler_id); return;
        case 0x80064F88u: sub_80064F88(0u, handlers, handler_id); return;
        case 0x80064FC8u: sub_80064FC8(0u, handlers, handler_id); return;
        case 0x80065008u: sub_80065008(0u, handlers, handler_id); return;
        case 0x80065070u: sub_80065070(0u, handlers, handler_id); return;
        case 0x800650B0u: sub_800650B0(0u, handlers, handler_id); return;
        case 0x8006517Cu: sub_8006517C(0u, handlers, handler_id); return;
        case 0x8006520Cu: sub_8006520C(0u, handlers, handler_id); return;
        }
    }
    if (!view || !xport_memory_readable(view, 28u))
        runtime_error("Invalid native message callback view", callback);
    if (!peer_overlay) {
        switch (callback) {
        case 0x80069514u: message_callback_80069514_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80069714u: message_callback_80069714_refs_native(xport_host_ref(view), handlers); return;
        case 0x800698F0u: message_callback_800698F0_refs_native(xport_host_ref(view)); return;
        case 0x80069968u: message_callback_80069968_refs_native(xport_host_ref(view)); return;
        case 0x80069A08u: message_callback_80069A08_refs_native(xport_host_ref(view)); return;
        case 0x80069B14u: message_callback_80069B14_refs_native(xport_host_ref(view)); return;
        case 0x80069B88u: message_callback_80069B88_refs_native(xport_host_ref(view)); return;
        case 0x80069FC4u: message_callback_80069FC4_refs_native(xport_host_ref(view)); return;
        case 0x8006A184u: message_callback_8006A184_refs_native(xport_host_ref(view)); return;
        }
    } else {
        switch (callback) {
        case 0x80064658u: message_callback_80064658_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80064858u: message_callback_80064858_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80064A34u: message_callback_80064A34_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80064AACu: message_callback_80064AAC_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80064B4Cu: message_callback_80064B4C_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80064C58u: message_callback_80064C58_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80064CCCu: message_callback_80064CCC_refs_native(xport_host_ref(view), handlers, handler_id); return;
        case 0x80065108u: message_callback_80065108_refs_native(xport_host_ref(view), handlers, handler_id); return;
        }
    }
    runtime_error("Unsupported native message callback target", callback);
}

uint32 music_stream_start_path_native(uint32 image, const char *path, uint32 path_bytes)
{
    if (!((image == 0 && overlay_kind == 1) || (image == 1 && overlay_kind == 2)))
        runtime_error("Music path belongs to an unsupported overlay", image);
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) ||
        memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native music path", image);
#if defined(AP_WEB)
    native_music_frame();
    return 0;
#else
    if (image == 0) return level_music_start_refs_native(xport_host_ref((void *)path), path_bytes);
    return level2p_music_start_refs_native(xport_host_ref((void *)path), path_bytes);
#endif
}

#if defined(AP_WEB)
void native_music_frame(void)
{
    uint32 mission, level, selected, paused;
    char filename[80];
    if (overlay_kind == 0) { web_music_stop(); return; }
    if (overlay_kind == 1) {
        if (!r_u32(0x8009A5D8)) return;
        mission = r_u32(0x800939F4);
        level = r_u32(0x800939F8);
        paused = r_u32(0x8009A5E0) != 0;
    } else if (overlay_kind == 2) {
        if (!r_u32(0x800968E0)) return;
        selected = r_u32(0x8008FCD8);
        if (selected < 1 || selected > 7) runtime_error("Invalid music map", selected);
        mission = r_u32(0x8009688C + (selected - 1) * 4);
        level = r_u32(0x800968A8 + (selected - 1) * 4);
        paused = r_u32(0x800968E8) != 0;
    } else { web_music_stop(); return; }
    if (!mission || !level) return;
    snprintf(filename, sizeof(filename), "MUSIC/M%u_%u%s.VAG", mission, level,
        r_u32(0x80038658) ? "A" : "");
    web_music_update(filename, r_u32(0x8003864C), (sint32)paused);
}
#endif

uint32 script_selector_call_native(uint32 target, uint32 owner, uint32 instance, uint32 entry)
{

    if (overlay_kind == 1u) {
        switch (target) {
        case 0x800539A8u: return sub_800539A8(owner);
        case 0x800539B4u: return sub_800539B4(owner);
        default: break;
        }
    }
    else if (overlay_kind == 2u) {
        switch (target) {
        case 0x80053528u: return sub_80053528(owner);
        case 0x80053534u: return sub_80053534(owner);
        default: break;
        }
    }
    runtime_error("Unknown or inactive selector callback", target);
}

sint32 sdk_800195D0_native(uint8 *result)
{

    if (!files_ready) return -1;
    file_read_complete_native();
    return file_read_status;
}

void sdk_8002257C_ready_image_guest(uint32 callback, sint32 count, const char *image)
{

    runtime_error("Unavailable SDK/ABI boundary: sdk_8002257C_ready_image_guest", 0u);
}

sint32 sdk_atoi_guest(uint32 text)
{

    runtime_error("Unavailable SDK/ABI boundary: sdk_atoi_guest", 0u);
}

void sdk_cd_initialize_volume_native(void)
{
    runtime_error("Unavailable SDK/ABI boundary: sdk_cd_initialize_volume_native", 0u);
}

void sdk_cd_scalar_352ec_native(uint32 value)
{

    runtime_error("Unavailable SDK/ABI boundary: sdk_cd_scalar_352ec_native", 0u);
}

void sdk_ds_command_queue_flush_native(void)
{
    file_read_pending = 0u;
}

uint32 libds_initialize_native(void)
{
    return sdk_80019E20_native();
}

uint32 libds_reset_native(void)
{
#if defined(AP_WEB)
    web_music_stop();
#endif
    sdk_ds_command_queue_flush_native();
    file_read_callback = NULL;
    file_read_status = 0;
    return native_cd_reset();
}

sint32 libds_read_request_native(uint8 mode, uint32 position, uint8 command, uint32 callback, sint32 count, uint32 add_prefix)
{

    runtime_error("Unavailable SDK/ABI boundary: libds_read_request_native", 0u);
}

uint32 sdk_ds_command_write_native(uint8 command, uint32 parameters)
{

    runtime_error("Unavailable SDK/ABI boundary: sdk_ds_command_write_native", 0u);
}

void sdk_ds_stop_native(void)
{
    file_read_pending = 0u;
    file_read_status = 0;
}

typedef struct {
    va_list arguments;
    uint32 remaining;
} PrntNativeArguments;

static sint32 prnt_read_native_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    PrntNativeArguments *values = context;
    uint32 value, bytes = 11;
    const char *text;
    if (kind != PSX_FORMAT_SIGNED_WORD && kind != PSX_FORMAT_UNSIGNED_WORD &&
        kind != PSX_FORMAT_STRING_REFERENCE) return 0;
    value = va_arg(values->arguments, uint32);
    if (kind == PSX_FORMAT_STRING_REFERENCE) {
        if (!value) value = 0x80014D80;
        text = font_text_guest_native(value, &bytes);
        argument->reference = xport_host_ref((void *)text);
    } else argument->value = value;
    if (bytes > values->remaining)
        runtime_error("Diagnostic output exceeds signed return range", value);
    values->remaining -= bytes;
    return 1;
}

sint32 sdk_prnt_guest_native(sint32 descriptor, uint32 format, va_list arguments)
{
    static const char heap_format[] = "Custom heap initialization called (addr=0x%lX, size=%lud.\n";
    static const char return_format[] = "Returning from InitHeap()...\n";
    const char *text;
    uint32 length, index, literals, start, width, precision, modifier, zero;
    uint64 width_budget = 0;

    if (!format) return 0;
    if (format == 0x80036078u) {
        FORMAT_ARGUMENTS values = {0};
        uint32 defaults[3] = {0u, 0u, 0xFFFFFFFFu};
        char output[sizeof(heap_format) + 18u];
        uint32 count;
        text = psx_addr(format, sizeof(heap_format));
        if (!text || memcmp(text, heap_format, sizeof(heap_format)))
            runtime_error("Changed heap diagnostic format", format);
        values.count = 2u;
        values.kinds[0] = values.kinds[1] = PSX_FORMAT_UNSIGNED_WORD;
        values.values[0].value = va_arg(arguments, uint32);
        values.values[1].value = va_arg(arguments, uint32);
        count = psx_format_arguments_bounded(xport_host_ref(output), sizeof(output),
            xport_guest_ref(format), xport_host_ref(defaults), format_read_argument, &values);
#ifdef _DEBUG
        fputs(output, stdout);
        fflush(stdout);
#endif
        /* original prnt counts converted fields but excludes ordinary literals */
        return (sint32)(count - (sizeof(heap_format) - 1u - 6u));
    }
    if (format == 0x800360E0u) {
        text = psx_addr(format, sizeof(return_format));
        if (!text || memcmp(text, return_format, sizeof(return_format)))
            runtime_error("Changed heap return diagnostic", format);
#ifdef _DEBUG
        fputs(text, stdout);
        fflush(stdout);
#endif
        return 0;
    }
    text = font_text_guest_native(format, &length);
    literals = length;
    for (index = 0; index < length; ++index) {
        if (text[index] != '%') continue;
        start = index++;
        zero = 0;
        while (index < length && strchr("-+ 0", text[index])) {
            if (text[index] == '0') zero = 1;
            ++index;
        }
        width = 0;
        while (index < length && text[index] >= '0' && text[index] <= '9') {
            width = width * 10 + (uint32)(text[index++] - '0');
            if (width > 512) runtime_error("Unsupported diagnostic field width", format);
        }
        precision = 0xFFFFFFFF;
        if (index < length && text[index] == '.') {
            precision = 0;
            ++index;
            while (index < length && text[index] >= '0' && text[index] <= '9') {
                precision = precision * 10 + (uint32)(text[index++] - '0');
                if (precision > 512) runtime_error("Unsupported diagnostic string precision", format);
            }
        }
        modifier = 0;
        if (index < length && strchr("hlL", text[index])) modifier = (uint8)text[index++];
        if (index >= length || !strchr("diuoxXsc%", text[index]) ||
            (precision != 0xFFFFFFFF && text[index] != 's') ||
            (modifier && !strchr("diuoxX", text[index])) ||
            (modifier == 'h' && !strchr("di", text[index])) ||
            (zero && strchr("sc%", text[index])) ||
            (text[index] == '%' && index != start + 1))
            runtime_error("Unavailable SDK/ABI boundary: sdk_prnt_guest_native", format);
        literals -= index - start + 1;
        width_budget += width;
    }
    if (width_budget + length > 0x7FFFFFFE)
        runtime_error("Diagnostic field widths exceed signed return range", format);
    if (literals == length) {
#ifdef _DEBUG
        fputs(text, stdout);
        fflush(stdout);
#endif
        return 0;
    }
    {
        PrntNativeArguments values;
        uint32 defaults[3] = {0u, 0u, 0u};
        uint32 capacity, count;
        char *output;
        values.remaining = 0x7FFFFFFE - length - (uint32)width_budget;
        va_copy(values.arguments, arguments);
        count = psx_format_arguments_count(xport_guest_ref(format), xport_host_ref(defaults),
            prnt_read_native_argument, &values);
        va_end(values.arguments);
        capacity = count + 1;
        output = malloc(capacity);
        if (!output) runtime_error("Cannot allocate diagnostic output", format);
        values.remaining = 0x7FFFFFFE - length - (uint32)width_budget;
        va_copy(values.arguments, arguments);
        count = psx_format_arguments_bounded(xport_host_ref(output), capacity,
            xport_guest_ref(format), xport_host_ref(defaults), prnt_read_native_argument, &values);
        va_end(values.arguments);
#ifdef _DEBUG
        fwrite(output, 1, count, stdout);
        fflush(stdout);
#endif
        free(output);
        return (sint32)(count - literals);
    }
}

uint32 sdk_sequence_key_off_protected_native(sint16 sequence)
{
    SpuVmState *state = spu_vm_state();
    if (state->events.voice_count > 24u)
        runtime_error("Invalid sequence key-off voice count", state->events.voice_count);
    if (state->events.voice_count && state->protection)
        runtime_error("Unsupported protected sequence key-off profile", state->protection);
    return spu_sequence_vm_sequence_key_off(sequence);
}

void sound_voice_volume_native(uint32 voice, sint16 *left, sint16 *right)
{
    SpuVoiceAttr attributes = {0};
    uint16 volume;
    if (voice >= 24u || !left || !right || !spu_dma_event_state.initialized)
        runtime_error("Invalid native voice volume query", voice);
    attributes.voice = 1u << voice;
    attributes.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    SpuGetVoiceAttr(&attributes);
    volume = (uint16)attributes.volume.left;
    *left = (sint16)(volume < 0x4000u ? volume : volume - 0x8000u);
    volume = (uint16)attributes.volume.right;
    *right = (sint16)(volume < 0x4000u ? volume : volume - 0x8000u);
}

static uint32 sequence_flush_native(void)
{
    SsFlush();
    /* the pump discards this callback's transport result */
    return 0u;
}

static uint32 sequence_delta_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_read_delta(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_next_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_next_separation(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_end_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_end_of_track(&spu_sequence_scheduler, sequence, separation,
        sequence_next_native, sdk_sequence_key_off_protected_native);
}

static uint32 sequence_event_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_read_event(&spu_sequence_scheduler, sequence, separation,
        &spu_sequence_handlers, sequence_delta_native, sequence_end_native);
}

static uint32 sequence_play_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_play_tick(&spu_sequence_scheduler, sequence, separation,
        sequence_event_native);
}

static uint32 sequence_get_volume_native(sint16 handle, uint16 *left, uint16 *right)
{
    return spu_sequence_vm_get_sequence_volume(&spu_sequence_scheduler, handle, left, right);
}

static uint32 sequence_set_volume_native(sint16 handle, sint16 left, sint16 right, sint16 mode)
{
    return spu_sequence_vm_set_sequence_volume(&spu_sequence_scheduler, handle, left, right, mode);
}

static uint32 sequence_ramp_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_crescendo(&spu_sequence_scheduler, sequence, separation,
        sequence_get_volume_native, sequence_set_volume_native);
}

static void sequence_tempo_native(sint16 sequence, sint16 separation)
{
    spu_sequence_scheduler_tempo_ramp(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_pause_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_pause(&spu_sequence_scheduler, sequence, separation,
        sdk_sequence_key_off_protected_native);
}

static void sequence_resume_native(sint16 sequence, sint16 separation)
{
    spu_sequence_scheduler_resume(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_stop_native(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_stop(&spu_sequence_scheduler, sequence, separation,
        sdk_sequence_key_off_protected_native);
}

void sequence_bind_native(void)
{
    static const SpuSequencePumpOps operations = {
        sequence_flush_native, sequence_play_native, sequence_ramp_native, sequence_ramp_native,
        sequence_tempo_native, sequence_pause_native, sequence_resume_native, sequence_stop_native
    };
    spu_sequence_bind_pump(&operations);
    spu_sequence_clock()->tick = SsSeqCalledTbyT;
}

uint32 sdk_spu_write_by_io_guest_native(uint32 source, uint32 bytes)
{
    uint64 readable = ((uint64)bytes + 1u) & ~(uint64)1u;
    const uint8 *input = NULL;
    uint32 before, status;
    if (bytes) {
        if ((source & 1u) || readable > 0xFFFFFFFFu)
            runtime_error("Invalid halfword SPU PIO source span", source);
        input = (const uint8 *)psx_addr(source, (uint32)readable);
        if (!input) runtime_error("Unmapped SPU PIO source", source);
    }
    before = r_u16(SPU_REGISTER_BASE + 430) & 0x7FFu;
    _spu_writeByIO(input, bytes);
    status = r_u16(SPU_REGISTER_BASE + 430) & 0x7FFu;
    if (status != before)
        runtime_error("SPU PIO did not restore native transfer status", source);
    return status;
}

sint32 sprintf_guest_argument_native(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *cursor = context;
    uint32 value;
    if (!cursor || !argument || kind > PSX_FORMAT_COUNT32_REFERENCE) return 0;
    value = r_u32(*cursor);
    *cursor += 4u;
    if (kind >= PSX_FORMAT_STRING_REFERENCE) argument->reference = xport_guest_ref(value);
    else argument->value = value;
    return 1;
}

void sprintf_guest_string_integer_guest(uint32 destination, uint32 format, uint32 format_bytes, uint32 string, sint32 value)
{
    FORMAT_ARGUMENTS arguments = {0};
    format_require_guest_format_span(format, format_bytes);
    arguments.count = 2u;
    arguments.kinds[0] = PSX_FORMAT_STRING_REFERENCE;
    arguments.values[0].reference = xport_guest_ref(string);
    arguments.kinds[1] = PSX_FORMAT_SIGNED_WORD;
    arguments.values[1].value = (uint32)value;
    psx_format_arguments(xport_guest_ref(destination), xport_guest_ref(format),
        xport_guest_ref(0x8002E168u), format_read_argument, &arguments);
}

void sprintf_guest_two_unsigned_guest(uint32 destination, uint32 format, uint32 format_bytes, uint32 first, uint32 second)
{
    FORMAT_ARGUMENTS arguments = {0};
    format_require_guest_format_span(format, format_bytes);
    arguments.count = 2u;
    arguments.kinds[0] = PSX_FORMAT_UNSIGNED_WORD;
    arguments.values[0].value = first;
    arguments.kinds[1] = PSX_FORMAT_UNSIGNED_WORD;
    arguments.values[1].value = second;
    psx_format_arguments(xport_guest_ref(destination), xport_guest_ref(format),
        xport_guest_ref(0x8002E168u), format_read_argument, &arguments);
}

void sprintf_require_native_guest_profile(uint32 output, uint32 format, uint32 arguments)
{
    sprintf_require_native_variadic_profile(output, format);
    if (arguments && !psx_addr(arguments, 4u))
        runtime_error("Invalid formatter argument cursor", arguments);
}

void sprintf_require_native_variadic_profile(uint32 output, uint32 format)
{
    size_t available;
    const char *text;
    if (!output || !psx_addr(output, 1u)) runtime_error("Invalid formatter output", output);
    text = psx_addr_available(format, &available);
    if (!format || !text || !memchr(text, 0, available))
        runtime_error("Unterminated formatter input", format);
    if (!psx_addr(0x8002E168u, 12u)) runtime_error("Invalid formatter defaults", 0x8002E168u);
}

sint32 sprintf_variadic_argument_native(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    va_list *arguments = context;
    uint32 value;
    if (!arguments || !argument || kind > PSX_FORMAT_COUNT32_REFERENCE) return 0;
    /* translated variadic calls carry guest scalars and pointers as uint32 words */
    value = va_arg(*arguments, uint32);
    if (kind >= PSX_FORMAT_STRING_REFERENCE) argument->reference = xport_guest_ref(value);
    else argument->value = value;
    return 1;
}

uint32 spu_transfer_callback_guest_native(uint32 callback)
{
    return spu_transfer_callback_image_guest(callback, NULL);
}

static void spu_level_transfer_callback_native(void)
{
    if (overlay_kind != 1u)
        runtime_error("Inactive SPU transfer callback overlay", 0x8008A6D8u);
    level_sub_8008A6D8();
}

static void spu_level2p_transfer_callback_native(void)
{
    if (overlay_kind != 2u)
        runtime_error("Inactive SPU transfer callback overlay", 0x80089188u);
    level2p_sub_80089188();
}

uint32 spu_transfer_callback_image_guest(uint32 callback, const char *image)
{
    uint32 kind = spu_callback_image_kind_native(image);
    PsxInterruptCallback next = NULL, previous;
    if (callback) {
        if (kind == 1u && callback == 0x8008A6D8u)
            next = spu_level_transfer_callback_native;
        else if (kind == 2u && callback == 0x80089188u)
            next = spu_level2p_transfer_callback_native;
        else
            runtime_error("Unknown guest SPU transfer callback", callback);
    }
    previous = SpuSetTransferCallback(next);
    if (!previous) return 0u;
    if (previous == spu_level_transfer_callback_native) return 0x8008A6D8u;
    if (previous == spu_level2p_transfer_callback_native) return 0x80089188u;
    SpuSetTransferCallback(previous);
    runtime_error("Unknown previous native SPU transfer callback", callback);
}

uint32 strcat_guest(uint32 destination, uint32 source)
{
    uint32 destination_length, source_bytes, required;
    char *output;
    const char *input;
    if (!destination || !source) return 0;
    destination_length = strlen_guest(destination);
    source_bytes = strlen_guest(source) + 1;
    output = (char *)psx_addr(destination, destination_length + 1);
    input = (const char *)psx_addr(source, source_bytes);
    if (!output || !input)
        runtime_error("Invalid guest append string mapping", destination);
    if (output + destination_length == input + source_bytes - 1) return 0;
    if (source_bytes > 0xFFFFFFFF - destination_length)
        runtime_error("Guest append string size overflow", destination);
    required = destination_length + source_bytes;
    output = (char *)psx_addr(destination, required);
    if (!output) runtime_error("Invalid guest append destination", destination);
    return sub_8001ABC8(output, required, input, source_bytes) ? destination : 0;
}

uint32 strcpy_guest(uint32 destination, uint32 source)
{
    uint32 bytes;
    void *output;
    const void *input;
    uintptr output_address, input_address;
    if (!destination || !source) return 0;
    bytes = strlen_guest(source) + 1;
    output = psx_addr(destination, bytes);
    input = psx_addr(source, bytes);
    if (!output || !input)
        runtime_error("Invalid guest copy string mapping", destination);
    output_address = (uintptr)output;
    input_address = (uintptr)input;
    if (output_address > input_address && output_address - input_address < bytes)
        runtime_error("Forward-overlapping guest string copy", destination);
    memmove(output, input, bytes);
    return destination;
}

STREAM_CALLBACK stream_callback_guest_native(uint32 callback)
{

    runtime_error("Unavailable SDK/ABI boundary: stream_callback_guest_native", 0u);
}

static sint32 heap_allocation_native(uint32 address, uint32 *base, uint32 *capacity)
{
    uint32 start = r_u32(0x80039D68u);
    uint32 tail = r_u32(0x80039C48u);
    uint32 block, units, owner, flags, checksum, end;
    if (start > 0xFFFFFFF0u) return 0;
    block = (start + 15u) & ~15u;
    if (tail < block || (tail & 15u) || tail - block > 0x200000u - 16u ||
        !psx_addr(block, tail - block + 16u)) return 0;
    while (block < tail) {
        units = r_u32(block);
        owner = r_u32(block + 4u);
        flags = r_u32(block + 8u);
        checksum = r_u32(block + 12u);
        if (!units || units > (tail - block) / 16u ||
            units + owner + flags + checksum != 0xB562439Fu) return 0;
        end = block + units * 16u;
        if (address >= block + 16u && address < end) {
            if (!(flags & 0x80000000u)) return 0;
            *base = block + 16u;
            *capacity = end - *base;
            return 1;
        }
        block = end;
    }
    return 0;
}

void tsp_resource_forget_native(uint32 allocation)
{
    uint32 image, slot;
    for (image = 0; image < 2; ++image)
        for (slot = 0; slot < 4; ++slot)
            if (!allocation || tsp_resources[image][slot].allocation == allocation)
                memset(&tsp_resources[image][slot], 0, sizeof(TspResourceSpan));
}

void tsp_resource_register_native(uint32 peer_overlay, uint32 index, uint32 data, uint32 bytes, uint32 streaming)
{
    TspResourceSpan *span;
    uint32 allocation, capacity, offset;
    if (peer_overlay > 1 || index >= 4 || overlay_kind != peer_overlay + 1)
        runtime_error("Invalid TSP resource slot", index);
    span = &tsp_resources[peer_overlay][index];
    memset(span, 0, sizeof(*span));
    if (!data) return;
    if (!bytes || !heap_allocation_native(data, &allocation, &capacity))
        runtime_error("TSP resource has no allocated storage", data);
    offset = data - allocation;
    if (bytes > capacity - offset || !psx_addr(data, bytes))
        runtime_error("TSP file exceeds its allocated storage", data);
    span->data = data;
    span->bytes = bytes;
    span->allocation = allocation;
    span->flags = r_u32(allocation - 8);
    span->streaming = streaming;
}

sint32 tsp_resource_span_native(uint32 root, uint32 *data, uint32 *bytes)
{
    TspResourceSpan *span;
    uint32 image, slot, material, allocation, capacity, offset;
    if (!data || !bytes) runtime_error("Missing TSP span outputs", root);
    *data = 0;
    *bytes = 0;
    if (overlay_kind != 1 && overlay_kind != 2) return 0;
    image = overlay_kind - 1;
    for (slot = 0; slot < 4; ++slot) {
        span = &tsp_resources[image][slot];
        if (!span->data) continue;
        material = (image ? 0x80094C6C : 0x8009898C) + slot * 256;
        if (r_u32(material + 16) != span->data || r_u32(material + 20) != root)
            continue;
        if ((root & 3) || root < span->data || root - span->data >= span->bytes)
            return 0;
        if (span->streaming && r_u32(image ? 0x800A94C8 : 0x800AA184) == slot)
            return 0;
        if (!heap_allocation_native(span->data, &allocation, &capacity) ||
            allocation != span->allocation || r_u32(allocation - 8) != span->flags)
            return 0;
        offset = span->data - allocation;
        if (span->bytes > capacity - offset || !psx_addr(span->data, span->bytes))
            return 0;
        *data = span->data;
        *bytes = span->bytes;
        return 1;
    }
    return 0;
}

static uint32 resource_bytes_native(uint32 resource)
{
    uint32 base, capacity, count, index, entry, offset, bytes;
    if (!heap_allocation_native(resource, &base, &capacity)) return 0u;
    if (resource == base) return capacity;
    if (capacity < 72u) return 0u;
    count = r_u32(base + 64u);
    if (count > (capacity - 72u) / 80u) return 0u;
    for (index = 0u; index < count; ++index) {
        entry = base + 72u + index * 80u;
        bytes = r_u32(entry + 68u);
        offset = r_u32(entry + 72u);
        if (offset > capacity || bytes > capacity - offset) return 0u;
        if (resource >= base + offset && resource - (base + offset) < bytes)
            return bytes - (resource - (base + offset));
    }
    return 0u;
}

const char *font_text_guest_native(uint32 address, uint32 *length)
{
    uint32 available = 0, offset;
    const char *text, *end;
    if (length) *length = 0;
    if (!address) return NULL;
    if (resident_image_bytes && address >= resident_image_base && address < 0x80039D90) {
        offset = address - resident_image_base;
        if (offset < resident_image_bytes) {
            available = resident_image_bytes - offset;
            if (available > 0x80039D90 - address)
                available = 0x80039D90 - address;
        }
    }
    if (!available && overlay_entry_bytes && address >= 0x80039D90) {
        offset = address - 0x80039D90;
        if (offset <= overlay_entry_bytes)
            available = overlay_entry_bytes - offset + 1;
    }
    if (!available) available = resource_bytes_native(address);
    if (!available) runtime_error("Font text is outside a live owner", address);
    text = (const char *)psx_addr(address, available);
    if (!text) runtime_error("Unmapped live font text", address);
    end = memchr(text, 0, available);
    if (!end) runtime_error("Font text is not terminated within its owner", address);
    if (length) *length = (uint32)(end - text);
    return text;
}

uint32 tim_resource_extent_native(uint32 data)
{
    uint32 available = resource_bytes_native(data);
    if ((data & 3) || available < 4 || !psx_addr(data, available))
        runtime_error("TIM data is outside a live bounded resource", data);
    return available;
}

uint32 tim_upload_count_guest_native(uint32 image, uint32 data)
{
    uint32 available;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("TIM upload belongs to a different overlay", image);
    available = tim_resource_extent_native(data);
    if (!image) return sub_80086670(data, available);
    return level2p_sub_80085AD0(data);
}

const char *tsp_prefix_native(uint32 resource)
{
    uint32 available = resource_bytes_native(resource);
    const char *prefix;
    if (!available)
        runtime_error("TSP prefix is outside a live resource", resource);
    prefix = (const char *)psx_addr(resource, available);
    if (!prefix || !memchr(prefix, 0, available))
        runtime_error("TSP prefix is not terminated within its resource", resource);
    return prefix;
}

sint16 vab_open_head_guest(uint32 header, uint32 header_bytes, sint16 requested_bank)
{
    uint32 base, capacity;
    const uint8 *view;
    if (!heap_allocation_native(header, &base, &capacity) ||
        header_bytes > capacity - (header - base)) return -1;
    view = psx_addr(header, header_bytes);
    if (!view) return -1;
    return spu_vab_open_head_allocated(view, header_bytes, requested_bank);
}

void vab_require_native_close_profile(sint16 bank)
{
    if ((uint16)bank >= 16u) runtime_error("Invalid native VAB bank", (uint32)(sint32)bank);
}

sint16 vab_transfer_body_guest(uint32 resource, uint32 header_bytes, sint16 bank)
{
    SpuVabNativeView view;
    uint32 available = resource_bytes_native(resource), declared;
    const uint8 *body;
    if (available < 24u || header_bytes > available || !spu_vab_native_view(bank, &view)) return -1;
    declared = r_u32(resource + 12u);
    if (declared > available || declared < header_bytes || view.body_bytes > declared - header_bytes)
        return -1;
    body = psx_addr(resource + header_bytes, view.body_bytes);
    if (!body) return -1;
    return sub_8001FB68(body, view.body_bytes, bank);
}

static void level_vsync_callback(void)
{
    if (overlay_kind != 1u) runtime_error("Expired LEVEL VBlank callback", 0x80090D38u);
    level_sub_80090D38();
}

static void level2p_vsync_callback(void)
{
    if (overlay_kind != 2u) runtime_error("Expired LEVEL2P VBlank callback", 0x8008D008u);
    level2p_sub_8008D008();
}

uint32 vsync_callback_image_guest(uint32 slot, uint32 callback, const char *image)
{
    PsxInterruptCallback next = NULL, previous, dispatcher = NULL;
    uint32 kind = overlay_kind, result;
    uint16 interrupt_mask = 0;
    sint32 interrupts_enabled;
    if (slot >= 8u) runtime_error("Invalid VBlank callback slot", slot);
    if (image) {
        if (!strcmp(image, "LEVEL.BIN")) kind = 1u;
        else if (!strcmp(image, "LEVEL2P.BIN")) kind = 2u;
        else if (!strcmp(image, "SLUS_009.74")) kind = 0u;
        else runtime_error("Unknown VBlank callback image", callback);
        if (kind && kind != overlay_kind) runtime_error("Inactive VBlank callback image", callback);
    }
    if (callback) {
        if (kind == 1u && callback == 0x80090D38u) next = level_vsync_callback;
        else if (kind == 2u && callback == 0x8008D008u) next = level2p_vsync_callback;
        else runtime_error("Unmapped VBlank callback", callback);
        if (!psx_callback_driver.initialized)
            runtime_error("VBlank callback driver is not initialized", callback);
    }
    interrupts_enabled = xport_bios_enter_critical();
    if (next) {
        interrupt_mask = psx_irq_native_mask_exchange(0);
        dispatcher = InterruptCallback(0, trapIntrVSync);
        if (dispatcher && dispatcher != trapIntrVSync) {
            InterruptCallback(0, dispatcher);
            psx_irq_native_mask_exchange(interrupt_mask);
            if (interrupts_enabled) xport_bios_exit_critical();
            runtime_error("Incompatible VBlank IRQ dispatcher", callback);
        }
    }
    previous = setIntrVSync(slot, next);
    if (!previous) result = 0;
    else if (previous == level_vsync_callback) result = 0x80090D38;
    else if (previous == level2p_vsync_callback) result = 0x8008D008;
    else {
        setIntrVSync(slot, previous);
        if (next) {
            if (!dispatcher) InterruptCallback(0, NULL);
            psx_irq_native_mask_exchange(interrupt_mask);
        }
        if (interrupts_enabled) xport_bios_exit_critical();
        runtime_error("Unmapped prior VBlank callback", callback);
    }
    if (next)
        psx_irq_native_mask_exchange(dispatcher ? interrupt_mask : interrupt_mask | 1);
    if (interrupts_enabled) xport_bios_exit_critical();
    return result;
}

void vsync_require_native_clock_profile(void)
{
    if (!psx_callback_driver.initialized)
        runtime_error("VBlank requires initialized native callbacks", 0u);
}

void xport_bind_native_spu_transfer(void)
{
    SpuNativeTransferGuestBinding binding;
    binding.requested_mode = 0x8003035Cu;
    binding.normalized_mode = 0x800302D8u;
    binding.address_units = 0x800302D4u;
    binding.completion = 0x800302F0u;
    binding.completion_callback = 0x800302F4u;
    binding.source_address = 0x80030310u;
    binding.dma_blocks = 0x80030314u;
    binding.address_shift = r_u32(0x800302E4u);
    if (!spu_bind_native_transfer_guest(&binding)) runtime_error("Invalid native SPU transfer binding", 0u);
}









void native_irq_prepare(uint32 environment, uint32 (*handler)(void))
{

    runtime_error("Unavailable SDK/ABI boundary: native_irq_prepare", 0x800266BCu);
}

static void native_irq_install(uint32 environment)
{

    runtime_error("Unavailable SDK/ABI boundary: native_irq_install", 0x800266F8u);
}

void load_executable(void)
{
    const char *path = "DATA/SLUS_009.74";
    FILE *file;
    uint8 header[2048];
    uint32 address, bytes, entry;
    void *destination;
    file = xport_fopen(path, "rb");
    if (!file) runtime_error("Cannot open SLUS_009.74", 0u);
    if (xport_fread(header, 1u, sizeof(header), file) != sizeof(header) || memcmp(header, "PS-X EXE", 8u))
    {
        fclose(file);
        runtime_error("Invalid PS-X EXE header", 0u);
    }
    memcpy(&address, header + 0x18u, sizeof(address));
    memcpy(&bytes, header + 0x1Cu, sizeof(bytes));
    memcpy(&entry, header + 0x10u, sizeof(entry));
    if (entry != 0x8001DFD4u)
    {
        fclose(file);
        runtime_error("Unsupported PS-X EXE entry", entry);
    }
    destination = xport_guest_ptr(address, bytes);
    if (!destination || !bytes || xport_fread(destination, 1u, bytes, file) != bytes)
    {
        fclose(file);
        runtime_error("Invalid PS-X EXE payload", address);
    }
    fclose(file);
    resident_image_base = address;
    resident_image_bytes = bytes;
    overlay_entry_bytes = 0;
    overlay_entry_pending = 0;
    if (r_u32(0x8002E128u) != 0x1F801070u || r_u32(0x8002E12Cu) != 0x1F801100u ||
        r_u32(0x8002E130u) != 0x10u || r_u32(0x8002E134u) != 0x20u ||
        r_u32(0x8002E138u) != 0x40u || r_u32(0x8002E13Cu) != 1u)
        runtime_error("Unsupported native root-counter profile", 0x8002E128u);
    psx_root_counter_bind(0x8002E128u, 0x8002E130u);
    psx_native_bus_bind();
}

void *draft_guest_pointer(uint32 address, uint32 bytes)
{
    void *pointer = xport_guest_ptr(address, bytes);
    if (!pointer) runtime_error("Unmapped guest pointer", address);
    return pointer;
}

uint32 draft_local_address(const void *buffer, uint32 bytes)
{
    XportMemoryRegion region;
    uint32 offset;
    if (xport_memory_pointer_identity(buffer, bytes, &region, &offset) && region == XPORT_MEMORY_DRAM)
        return 0x80000000u + offset;
    /* TODO Preserve local buffer lifetime and copy-back through a guest-address adapter */
    runtime_error("Missing local buffer adapter", 0u);
    return 0u;
}

uint32 native_irq_return(void)
{
    runtime_error("Unavailable SDK/ABI boundary: native_irq_return", 0x800269A8u);
}

static uint32 game_call_dispatch(uint32 address, va_list arguments);

void dma_completion_notify_native(uint32 channel)
{
    if (channel >= 7u) runtime_error("Invalid native DMA channel", channel);
    dma_pending |= 1u << channel;
    draft_indirect_call(0x80026754u);
}

uint32 native_reset_graph(uint32 mode)
{
    return sub_80016B60(mode);
}

static void asset_name(uint32 filename, char name[128])
{
    uint32 index, input = filename;
    uint8 byte;
    while (r_u8(input) == 0x5C || r_u8(input) == '/') ++input;
    for (index = 0; index < 127; ++index) {
        byte = r_u8(input++);
        if (!byte || byte == ';') break;
        if (byte >= 0x61) byte -= 0x20;
        name[index] = byte == 0x5C ? '/' : byte;
    }
    if (index == 127) {
        byte = r_u8(input);
        if (byte && byte != ';') runtime_error("Asset name exceeds native path capacity", filename);
    }
    name[index] = 0;
    if (!index || strstr(name, "..")) runtime_error("Invalid asset name", filename);
}

static FILE *open_asset(uint32 filename)
{
    char name[128], path[133];
    asset_name(filename, name);
    memcpy(path, "DATA/", 5);
    memcpy(path + 5, name, strlen(name) + 1);
    return xport_fopen(path, "rb");
}

static uint32 find_asset_metadata(uint32 result, char name[128])
{
    uint32 file_id, size;
    file_id = native_asset_info(name, &size);
    if (!file_id || !size) return 0;
    w_u32(result, file_id);
    w_u32(result + 4, size);
    return result;
}

uint32 native_find_asset(uint32 result, uint32 filename)
{
    char name[128];
    if (!files_ready) runtime_error("Native files are not initialized", filename);
    if (r_u8(filename) != 0x5C) return 0;
    if (!r_u8(filename + 1)) return 0;
    if (r_u8(filename + 1) == 0x5C) return 0xFFFFFFFF;
    asset_name(filename, name);
    return find_asset_metadata(result, name);
}

static size_t native_read(FILE *file, void *buffer, uint32 bytes)
{
    size_t received;
    file_read_status = 1;
    received = xport_fread(buffer, 1u, bytes, file);
    file_read_status = received == bytes ? 0 : -1;
    return received;
}

static sint32 native_cd_read_status(uint32 result)
{
    sint32 status = file_read_status;
    uint32 pending = 0u;
    if (r_u32(0x800CBB34u) == 1u) pending = 0x800CBB34u;
    else if (r_u32(0x800CBB24u) == 1u) pending = 0x800CBB24u;
    if (pending) {
        uint32 index;
        w_u32(pending, 0u);
        if (result) {
            for (index = 0u; index < 8u; ++index)
                w_u8(result + index, r_u8(pending + 5u + index));
        }
    }
    return status;
}

static uint32 asset_overlay_kind(const char *name, uint32 destination)
{
    if (destination == 0x80039D90) {
        if (!strcmp(name, "SHELL.BIN")) return 0;
        if (!strcmp(name, "LEVEL.BIN")) return 1;
        if (!strcmp(name, "LEVEL2P.BIN")) return 2;
    }
    return 0xFFFFFFFF;
}

static uint32 read_asset_stream(FILE *file, uint32 bytes, uint32 destination,
    uint32 overlay, uint32 *size)
{
    void *buffer;
    size_t received;
    uint32 owned = !destination, failed;
    if (destination == 0x80039D90) {
        overlay_entry_bytes = 0;
        overlay_entry_pending = 0;
    }
    *size = bytes;
    if (owned) destination = sub_80036BF0(*size + 1);
    if (!destination) { fclose(file); return 0; }
    buffer = psx_addr(destination, *size + 1);
    if (!buffer) {
        fclose(file);
        if (owned) sub_80036E44(destination);
        file_read_status = -1;
        return 0;
    }
    received = xport_fread(buffer, 1, *size, file);
    failed = received != *size || ferror(file);
    if (fclose(file)) failed = 1;
    if (failed) {
        if (owned) sub_80036E44(destination);
        file_read_status = -1;
        return 0;
    }
    w_u8(destination + *size, 0);
    file_read_status = 0;
    if (overlay != 0xFFFFFFFF) {
        tsp_resource_forget_native(0);
        overlay_kind = overlay;
        overlay_entry_bytes = bytes;
        overlay_entry_pending = 1;
    }
    return destination;
}

uint32 read_asset(uint32 filename, uint32 destination, uint32 *size)
{
    FILE *file;
    long bytes;
    uint32 overlay = 0xFFFFFFFF;
    char name[128];
    if (destination == 0x80039D90) {
        overlay_entry_bytes = 0;
        overlay_entry_pending = 0;
    }
    if (!files_ready) runtime_error("Native files are not initialized", filename);
    if (destination == 0x80039D90) {
        asset_name(filename, name);
        overlay = asset_overlay_kind(name, destination);
    }
    *size = 0;
    file_read_status = -1;
    file = open_asset(filename);
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (bytes = ftell(file)) < 0 ||
        (uint64)bytes > 0xFFFFFFFE || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        return 0;
    }
    return read_asset_stream(file, (uint32)bytes, destination, overlay, size);
}

uint32 native_load_file(uint32 filename, uint32 size_address, uint32 destination)
{
    uint32 size = 0u;
    uint32 result = read_asset(filename, destination, &size);
    if (size_address) w_u32(size_address, size);
    return result;
}

static uint32 read_resource_file(FILE *file, uint32 filename, uint32 destination, uint32 capacity, uint32 global_capacity)
{
    uint32 size, rounded;
    long length;
    void *buffer;
    if (!files_ready) runtime_error("Native files are not initialized", filename);
    file_read_status = -1;
    if (!file) runtime_error("Cannot open resource file", filename);
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) < 0 || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        runtime_error("Cannot determine resource size", filename);
    }
    size = (uint32)length;
    if (size > 0x7FFFF000) { fclose(file); runtime_error("Resource file too large", filename); }
    if (!size) { fclose(file); return 0; }
    rounded = size + 1;
    if (destination) {
        if (global_capacity) capacity = r_u32(0x8007A22C);
        if (rounded < 2 || (global_capacity ? (sint32)capacity < (sint32)rounded : rounded > capacity)) {
            fclose(file);
            return 0;
        }
    }
    if (!destination) destination = sub_80036BF0(rounded);
    if (!destination) { fclose(file); return 0; }
    buffer = psx_addr(destination, rounded);
    if (native_read(file, buffer, size) != size) {
        fclose(file);
        runtime_error("Short resource file read", filename);
    }
    fclose(file);
    w_u8(destination, 0);
    return destination;
}

uint32 native_load_resource(uint32 filename, uint32 destination, uint32 capacity)
{
    FILE *file = open_asset(filename);
    return read_resource_file(file, filename, destination, capacity, 0);
}

uint32 native_load_shell_resource(uint32 filename, uint32 destination)
{
    FILE *file = open_asset(filename);
    return read_resource_file(file, filename, destination, 0, 1);
}

static void asset_name_host(const char *filename, char name[128])
{
    uint32 index;
    uint8 byte;
    if (!filename) runtime_error("Missing native resource name", 0);
    while (*filename == '\\' || *filename == '/') ++filename;
    for (index = 0; index < 127; ++index) {
        byte = filename[index];
        if (!byte || byte == ';') break;
        if (byte >= 0x61) byte -= 0x20;
        name[index] = byte == 0x5C ? '/' : byte;
    }
    if (index == 127 && filename[index] && filename[index] != ';')
        runtime_error("Asset name exceeds native path capacity", 0);
    name[index] = 0;
    if (!index || strstr(name, "..")) runtime_error("Invalid native asset name", 0);
}

uint32 native_find_asset_host(uint32 result, const char *path, uint32 path_bytes)
{
    char name[128];
    if (!files_ready) runtime_error("Native files are not initialized", result);
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) ||
        memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native metadata path", result);
    if (path[0] != 0x5C) return 0;
    if (path_bytes == 2) return 0;
    if (path[1] == 0x5C) return 0xFFFFFFFF;
    asset_name_host(path, name);
    return find_asset_metadata(result, name);
}

static FILE *open_host_asset(const char *filename)
{
    char name[128], path[133];
    asset_name_host(filename, name);
    memcpy(path, "DATA/", 5);
    memcpy(path + 5, name, strlen(name) + 1);
    return xport_fopen(path, "rb");
}

uint32 read_cached_asset(uint32 file_id, uint32 requested, uint32 destination, uint32 *size)
{
    char name[128];
    uint32 logical_size, overlay = 0xFFFFFFFF;
    long physical_size;
    FILE *file;
    if (destination == 0x80039D90) {
        overlay_entry_bytes = 0;
        overlay_entry_pending = 0;
    }
    if (!files_ready) runtime_error("Native files are not initialized", file_id);
    *size = 0;
    file_read_status = -1;
    if (requested > 0xFFFFFFFE ||
        !native_asset_path(file_id, name, sizeof(name), &logical_size) || requested > logical_size) return 0;
    file = open_host_asset(name);
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (physical_size = ftell(file)) < 0 ||
        (uint64)physical_size != logical_size || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        return 0;
    }
    if (requested == logical_size) overlay = asset_overlay_kind(name, destination);
    return read_asset_stream(file, requested, destination, overlay, size);
}


uint32 file_load_refs_native(uint32 image, XportMemoryRef filename, uint32 filename_bytes, uint32 *size, uint32 buffer)
{
    char path[128];
    uint32 path_bytes, cached;
    FILE *file;
    long bytes;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("File load belongs to a different overlay", image);
    if (!size) runtime_error("Missing native file-size output", image);
    if (filename.kind == XPORT_MEMORY_REF_GUEST) {
        cached = cached_file_info_native(image, filename.guest_address);
        if (cached)
            return read_cached_asset(r_u32(cached), r_u32(cached + 4), buffer, size);
        return read_asset(filename.guest_address, buffer, size);
    }
    if (filename.kind != XPORT_MEMORY_REF_HOST)
        runtime_error("Invalid file-name reference", image);
    path_bytes = file_name_path_native(path, sizeof(path),
        (const char *)filename.host_pointer, filename_bytes);
    cached = file_cache_lookup_refs_native(image, xport_host_ref(path), path_bytes);
    if (cached)
        return read_cached_asset(r_u32(cached), r_u32(cached + 4), buffer, size);
    if (!files_ready) runtime_error("Native files are not initialized", image);
    *size = 0;
    file_read_status = -1;
    file = open_host_asset(path);
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (bytes = ftell(file)) < 0 ||
        (uint64)bytes > 0xFFFFFFFE || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        return 0;
    }
    return read_asset_stream(file, (uint32)bytes, buffer, 0xFFFFFFFF, size);
}

uint32 native_load_resource_host(const char *filename, uint8 reuse_buffer)
{
    uint32 destination = 0;
    FILE *file;
    if (reuse_buffer) destination = r_u32(0x8007A228);
    file = open_host_asset(filename);
    return read_resource_file(file, 0, destination, 0, 1);
}

uint32 resource_load_path_native(uint32 image, const char *path, uint32 path_bytes)
{
    FILE *file;
    long bytes;
    uint32 size;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("Resource path belongs to a different overlay", image);
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) ||
        memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native resource path", image);
    if (!files_ready) runtime_error("Native files are not initialized", image);
    file_read_status = -1;
    file = open_host_asset(path);
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (bytes = ftell(file)) < 0 ||
        (uint64)bytes > 0xFFFFFFFE || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        return 0;
    }
    return read_asset_stream(file, (uint32)bytes, 0, 0xFFFFFFFF, &size);
}

const char *level_resource_prefix_native(uint32 image, uint32 address)
{
    static const uint32 objects[][2] = {
        { 0x8003d360u, 8u },
        { 0x8003d368u, 5u },
        { 0x8003d370u, 8u },
        { 0x8003d378u, 8u },
        { 0x8003d380u, 8u },
        { 0x8003d388u, 8u },
        { 0x8003d390u, 8u },
        { 0x8003d398u, 8u },
        { 0x8003d3a0u, 8u },
        { 0x8003d3a8u, 8u },
        { 0x8003d3b0u, 8u },
        { 0x8003d3b8u, 8u },
        { 0x8003d3c0u, 8u },
        { 0x8003d3c8u, 8u },
        { 0x8003d3d0u, 8u },
        { 0x8003d3d8u, 8u },
        { 0x8003d3e0u, 8u },
        { 0x8003d3e8u, 8u },
        { 0x8003d3f0u, 8u },
        { 0x8003d3f8u, 8u },
        { 0x8003d400u, 8u },
        { 0x8003d408u, 8u },
        { 0x8003d410u, 7u },
        { 0x8003d418u, 8u },
        { 0x8003d420u, 8u },
        { 0x8003d428u, 8u },
        { 0x8003d430u, 8u },
        { 0x8003d438u, 8u },
        { 0x8003d440u, 8u },
        { 0x8003d538u, 5u },
        { 0x8003d540u, 5u },
        { 0x8003d548u, 5u },
        { 0x8003d550u, 5u },
        { 0x8003d558u, 5u }
    };
    uint32 index;
    const char *text;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("Resource string belongs to a different overlay", image);
    /* custom prefix allocation extents remain TODO */
    if ((!image && address == 0x800939E0) || (image == 1 && address == 0x8008FCC0))
        runtime_error("Unresolved custom resource prefix extent", address);
    if (image == 1) {
        for (index = 0; index < sizeof(objects) / sizeof(objects[0]); ++index) {
            if (address != objects[index][0]) continue;
            text = (const char *)psx_addr(address, objects[index][1]);
            if (!text || memchr(text, 0, objects[index][1]) != text + objects[index][1] - 1)
                runtime_error("Invalid bounded resource string object", address);
            return text;
        }
    }
    runtime_error("Unsupported resource string object", address);
    return NULL;
}

static const char *diagnostic_format_guest(uint32 format, uint32 format_bytes)
{
    const char *text;
    if (!format || !format_bytes) runtime_error("Missing diagnostic format span", format);
    text = (const char *)psx_addr(format, format_bytes);
    if (!text || memchr(text, 0, format_bytes) != text + format_bytes - 1)
        runtime_error("Invalid bounded diagnostic format", format);
    return text;
}

static const char *diagnostic_pair_format_guest(uint32 format, uint32 format_bytes, char first, char second)
{
    const char *text = diagnostic_format_guest(format, format_bytes);
    const char *conversion = strchr(text, '%');
    if (!conversion || conversion[1] != first)
        runtime_error("Unsupported first diagnostic conversion", format);
    conversion = strchr(conversion + 2, '%');
    if (!conversion ||
        (conversion[1] != second && !(second == 'x' && conversion[1] == 'X')) ||
        strchr(conversion + 2, '%'))
        runtime_error("Unsupported second diagnostic conversion", format);
    return text;
}

void printf_integer_pair_guest(uint32 format, uint32 format_bytes, sint32 first, sint32 second)
{
    const char *text = diagnostic_pair_format_guest(format, format_bytes, 'd', 'd');
    printf(text, (int)first, (int)second);
}

void printf_integer_hex_guest(uint32 format, uint32 format_bytes, sint32 decimal, uint32 hexadecimal)
{
    const char *text = diagnostic_pair_format_guest(format, format_bytes, 'd', 'x');
    printf(text, (int)decimal, (unsigned int)hexadecimal);
}

void printf_guest_string_integer_guest(uint32 format, uint32 format_bytes, uint32 string, sint32 value)
{
    const char *text = diagnostic_pair_format_guest(format, format_bytes, 's', 'd');
    const char *string_view;
    size_t available = 0;
    if (!string)
        runtime_error("Missing guest diagnostic string", string);
    string_view = psx_addr_available(string, &available);
    if (!string_view || !available || !memchr(string_view, 0, available))
        runtime_error("Unterminated guest diagnostic string", string);
    printf(text, string_view, (int)value);
}

void printf_host_string_integer_guest(uint32 format, uint32 format_bytes, const char *string, uint32 string_bytes, sint32 value)
{
    const char *text = diagnostic_pair_format_guest(format, format_bytes, 's', 'd');
    if (!string || !string_bytes || !xport_memory_readable(string, string_bytes) ||
        memchr(string, 0, string_bytes) != string + string_bytes - 1)
        runtime_error("Invalid bounded native diagnostic string", format);
    printf(text, string, (int)value);
}

void printf_no_arguments_guest(uint32 format, uint32 format_bytes)
{
    const char *text = diagnostic_format_guest(format, format_bytes);
    if (strchr(text, '%')) runtime_error("Unsupported no-argument diagnostic format", format);
    fputs(text, stdout);
}

void printf_integer_guest(uint32 format, uint32 format_bytes, sint32 value)
{
    const char *text = diagnostic_format_guest(format, format_bytes);
    const char *conversion = strchr(text, '%');
    if (!conversion || strchr(conversion + 1, '%'))
        runtime_error("Unsupported integer diagnostic format", format);
    if (!strncmp(conversion, "%ld", 3)) printf(text, (long)value);
    else if (!strncmp(conversion, "%d", 2)) printf(text, (int)value);
    else runtime_error("Unsupported integer diagnostic conversion", format);
}

uint32 strlen_guest_bounded(uint32 string, uint32 string_bytes)
{
    const char *text;
    if (!string) return 0;
    if (!string_bytes) runtime_error("Missing guest string span", string);
    text = (const char *)psx_addr(string, string_bytes);
    if (!text || !memchr(text, 0, string_bytes))
        runtime_error("Unterminated bounded guest string", string);
    return (uint32)strlen(text);
}

uint32 strlen_guest(uint32 string)
{
    const char *view, *terminator;
    size_t available = 0;
    uint32 string_bytes;
    if (!string) return 0u;
    view = psx_addr_available(string, &available);
    if (!view || !available)
        runtime_error("Missing guest string mapping", string);
    terminator = memchr(view, 0, available);
    if (!terminator)
        runtime_error("Unterminated guest string mapping", string);
    string_bytes = (uint32)(terminator - view) + 1u;
    return strlen_guest_bounded(string, string_bytes);
}

sint32 strcmp_guest_pair_native(uint32 left, uint32 right)
{
    const char *left_view, *right_view, *left_end, *right_end;
    size_t left_available = 0, right_available = 0;
    if (!left || !right) return left ? 1 : right ? -1 : 0;
    left_view = psx_addr_available(left, &left_available);
    right_view = psx_addr_available(right, &right_available);
    if (!left_view || !right_view || !left_available || !right_available)
        runtime_error("Missing guest comparison mapping", left);
    left_end = memchr(left_view, 0, left_available);
    right_end = memchr(right_view, 0, right_available);
    if (!left_end || !right_end)
        runtime_error("Unterminated guest comparison mapping", left);
    return strcmp_guest_native(left, (uint32)(left_end - left_view) + 1u,
        right_view, (uint32)(right_end - right_view) + 1u);
}

sint32 strcmp_guest_native(uint32 left, uint32 left_bytes, const char *right, uint32 right_bytes)
{
    const char *text;
    if (!left || !right) return left ? 1 : right ? -1 : 0;
    if (!right_bytes || !xport_memory_readable(right, right_bytes) ||
        memchr(right, 0, right_bytes) != right + right_bytes - 1)
        runtime_error("Invalid bounded native comparison string", left);
    if (!left_bytes) runtime_error("Missing comparison string span", left);
    text = (const char *)psx_addr(left, left_bytes);
    if (!text || !memchr(text, 0, left_bytes))
        runtime_error("Unterminated bounded comparison string", left);
    /* callers observe equality only; signed SDK byte ordering is not exported */
    return strcmp(text, right);
}

uint32 strcpy_guest_from_native(uint32 destination, uint32 destination_bytes, const char *source, uint32 source_bytes)
{
    char *output;
    uintptr output_address, source_address;
    if (!destination || !source) return 0;
    if (!source_bytes || source_bytes > destination_bytes ||
        !xport_memory_readable(source, source_bytes) ||
        memchr(source, 0, source_bytes) != source + source_bytes - 1)
        runtime_error("Invalid bounded native string copy", destination);
    output = (char *)psx_addr(destination, destination_bytes);
    if (!output) runtime_error("Invalid string destination", destination);
    output_address = (uintptr)output;
    source_address = (uintptr)source;
    if (output_address != source_address &&
        (output_address < source_address ? source_address - output_address < source_bytes :
                                          output_address - source_address < source_bytes))
        runtime_error("Overlapping native string copy", destination);
    if (output_address != source_address) strcpy(output, source);
    return destination;
}

uint32 cached_file_info_native(uint32 image, uint32 filename)
{
    char path[128];
    uint32 bytes;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("File cache belongs to a different overlay", image);
    bytes = filename_path_refs_native(1, xport_host_ref(path), sizeof(path), filename, 0);
    return file_cache_lookup_refs_native(image, xport_host_ref(path), bytes);
}

uint32 sdk_80019E20_native(void)
{
    uint32 filename = r_u32(0x800385AC);
    FILE *file;
    files_ready = 0u;
    file_read_pending = 0u;
    file_read_callback = NULL;
    file_read_status = 0;
    file = open_asset(filename);
    if (!file) runtime_error("Initial native asset unavailable", filename);
    if (fclose(file)) runtime_error("Cannot close initial native asset", filename);
    files_ready = 1;
    return 1;
}

uint32 file_read_range_native(uint32 image, uint32 file_id, uint32 offset, uint32 bytes, uint32 destination)
{
    uint8 *output;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("File read belongs to a different overlay", image);
    if (!files_ready) runtime_error("Native files are not initialized", file_id);
    output = bytes && destination ? psx_addr(destination, bytes) : NULL;
    if (!output) runtime_error("Invalid native file-read destination", destination);
    file_read_status = 1;
    if (!asset_read_bytes_native(file_id, offset, bytes, output)) {
        file_read_status = -1;
        return 0;
    }
    file_read_status = 0;
    file_read_pending = 1;
    return 1;
}

void file_read_complete_native(void)
{
    void (*callback)(void);
    if (!file_read_pending) return;
    callback = file_read_callback;
    file_read_pending = 0;
    if (callback) callback();
}

void file_stream_read_native(uint32 image, uint32 offset, uint32 bytes, uint32 slot)
{
    uint32 state, size, consumed, output, file_id, requested = bytes;
    if (image > 1 || slot > 1 || overlay_kind != image + 1)
        runtime_error("Invalid native file stream", image);
    state = (image ? 0x8008FDF4 : 0x80093B14) + slot * 32;
    size = r_u32(state + 8);
    consumed = r_u32(state + 12);
    if (consumed > size || offset != r_u32(state + 4))
        runtime_error("Invalid byte cursor in file stream", offset);
    if (bytes > size - consumed) bytes = size - consumed;
    if (!bytes) { w_u8(state + 0x1C, 0); return; }
    output = r_u32(state + 0x14);
    file_id = r_u32(r_u32(state));
    if (slot == 1 && bytes < requested)
        memset(draft_guest_pointer(output, requested), 0, requested);
    if (!file_read_range_native(image, file_id, offset, bytes, output)) {
        w_u8(state + 0x1D, 1);
        w_u8(state + 0x1C, 0);
        runtime_error("File stream read failed", file_id);
    }
    w_u32(state + 0x14, output + bytes);
    w_u32(state + 4, offset + bytes);
    w_u32(state + 12, consumed + bytes);
    requested = r_u32(state + 0x10);
    w_u32(state + 0x10, requested > bytes ? requested - bytes : 0);
    w_u8(state + 0x1C, consumed + bytes < size);
    file_read_complete_native();
}

static void level_file_read_complete(void)
{
    if (overlay_kind != 1)
        runtime_error("Expired LEVEL file-read callback", 0x800493A8);
    level_sub_800493A8();
}

static void level2p_file_read_complete(void)
{
    if (overlay_kind != 2)
        runtime_error("Expired LEVEL2P file-read callback", 0x80049D90);
    level2p_sub_80049D90();
}

uint32 ds_read_callback_image_guest(uint32 callback, const char *image)
{
    void (*next)(void) = NULL;
    void (*previous)(void);
    uint32 kind = overlay_kind;
    if (image) {
        if (!strcmp(image, "LEVEL.BIN")) kind = 1;
        else if (!strcmp(image, "LEVEL2P.BIN")) kind = 2;
        else runtime_error("Unsupported file-read callback image", callback);
        if (kind != overlay_kind)
            runtime_error("Inactive file-read callback image", callback);
    }
    if (callback) {
        if (kind == 1 && callback == 0x800493A8) next = level_file_read_complete;
        else if (kind == 2 && callback == 0x80049D90) next = level2p_file_read_complete;
        else runtime_error("Unresolved file-read callback", callback);
    }
    previous = file_read_callback;
    file_read_callback = next;
    file_read_pending = 0u;
    if (previous == level_file_read_complete) return 0x800493A8;
    if (previous == level2p_file_read_complete) return 0x80049D90;
    return 0u;
}

sint32 native_load_overlay(uint32 filename, uint32 destination)
{
    uint32 size = 0;
    if (!read_asset(filename, destination, &size)) return -1;
    if (destination != 0x80039D90 || !overlay_entry_bytes)
        runtime_error("Unknown native overlay", filename);
    return 0;
}

void main_overlay_entry_native(uint32 module, uint32 entry)
{
    static const uint32 entries[3] = { 0x8005FC28, 0x80064374, 0x8005F280 };
    static const uint32 sizes[3] = { 351912, 591120, 509472 };
    if (module >= 3 || module != overlay_kind || !overlay_entry_pending ||
        entry != entries[module] || overlay_entry_bytes != sizes[module])
        runtime_error("Overlay entry has no complete matching load", entry);
    overlay_entry_pending = 0;
    switch (module) {
    case 0: shell_sub_8005FC28(); break;
    case 1: level_sub_80064374(); break;
    case 2: level2p_sub_8005F280(); break;
    }
}

uint32 native_cd_reset(void)
{
    return files_ready;
}

static uint32 load_bsd_name_native(const char *name, XportMemoryRef count_out,
    uint32 (*choose_variant)(XportMemoryRef, uint32))
{
    FILE *file;
    uint32 header[512], asset, selected, bytes, logical_size;
    size_t received;
    long file_bytes;
    file = open_host_asset(name);
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (file_bytes = ftell(file)) < 0 ||
        (uint64)file_bytes < sizeof(header) ||
        (uint64)file_bytes > 0xFFFFFFFFu || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        file_read_status = -1;
        return 0;
    }
    logical_size = (uint32)file_bytes;
    if (native_read(file, header, sizeof(header)) != sizeof(header) || ferror(file)) {
        fclose(file);
        file_read_status = -1;
        return 0;
    }
    if ((sint32)header[0] >= 512) {
        fclose(file);
        file_read_status = -1;
        return 0;
    }
    asset = count_out.kind == XPORT_MEMORY_REF_GUEST ?
        choose_variant(xport_host_ref(header), count_out.guest_address) :
        bsd_choose_variant_refs_native(xport_host_ref(header), count_out);
    if (!asset) { file_read_status = -1; fclose(file); return 0u; }
    if (count_out.kind == XPORT_MEMORY_REF_GUEST) selected = r_u32(count_out.guest_address);
    else memcpy(&selected, count_out.host_pointer, sizeof(selected));
    /* retain the format prefix length and define allocation padding */
    bytes = header[selected] & ~2047u;
    memset(draft_guest_pointer(asset, bytes), 0, bytes);
    if (bytes > logical_size - sizeof(header)) bytes = logical_size - sizeof(header);
    received = native_read(file, draft_guest_pointer(asset, bytes), bytes);
    if (received != bytes || ferror(file)) {
        fclose(file); sub_80036E44(asset);
        file_read_status = -1;
        return 0;
    }
    if (fclose(file)) {
        sub_80036E44(asset);
        file_read_status = -1;
        return 0;
    }
    return asset;
}

uint32 native_load_bsd_asset(uint32 filename, uint32 count_out,
    uint32 (*choose_variant)(XportMemoryRef, uint32))
{
    char name[128];
    w_u32(count_out, 0u);
    if (!files_ready) runtime_error("Native files are not initialized", filename);
    file_read_status = -1;
    asset_name(filename, name);
    return load_bsd_name_native(name, xport_guest_ref(count_out), choose_variant);
}

uint32 bsd_load_path_native(uint32 image, const char *path, uint32 path_bytes, uint32 *selected)
{
    char name[128];
    uint32 value = 0;
    if (image > 1 || overlay_kind != image + 1)
        runtime_error("BSD path belongs to a different overlay", image);
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) ||
        memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native BSD path", image);
    if (!selected)
        runtime_error("Invalid native BSD selection output", image);
    memcpy(selected, &value, sizeof(value));
    if (!files_ready) runtime_error("Native files are not initialized", image);
    file_read_status = -1;
    asset_name_host(path, name);
    return load_bsd_name_native(name, xport_host_ref(selected),
        image ? level2p_sub_8004ACE8 : level_sub_8004A300);
}

uint32 draft_missing_call(uint32 address, ...)
{
    uint32 result;
    va_list arguments;
    /* Missing adapters must not re-enter their translated wrapper */
    if (address == 0x800266BCu)
        runtime_error("Missing native continuation adapter", address);
    if (address == 0x8001AD38u || address == 0x8001AF88u)
        runtime_error("Missing native BIOS adapter", address);
    va_start(arguments, address);
    result = game_call_dispatch(address, arguments);
    va_end(arguments);
    return result;
}

uint32 draft_indirect_call(uint32 target, ...)
{
    uint32 result;
    va_list arguments;
    va_start(arguments, target);
    result = game_call_dispatch(target, arguments);
    va_end(arguments);
    return result;
}

static uint32 game_call_dispatch(uint32 address, va_list arguments)
{
    uint32 a[18], i;
#ifdef _DEBUG
    /* defer these TODO entry and abi questions until a caller is identified */
    XASSERT(address < 0x80013690u || address >= 0x80013698u);
    XASSERT(address < 0x80014080u || address >= 0x80014128u);
    XASSERT(address < 0x800146C4u || address >= 0x8001476Cu);
#endif
    if (overlay_kind && address >= 0x80039D90u && address < 0x80200000u) {
        if (overlay_kind == 2) {
            switch (address) {
            case 0x80064A34u: sub_80064A34(va_arg(arguments, uint32), 0u, 0u); return 0u;
            case 0x80064AACu: sub_80064AAC(va_arg(arguments, uint32), 0u, 0u); return 0u;
            case 0x80064B4Cu: sub_80064B4C(va_arg(arguments, uint32), 0u, 0u); return 0u;
            case 0x80064BB8u: sub_80064BB8(0u, 0u, 0u); return 0u;
            case 0x80064E48u: sub_80064E48(0u, 0u, 0u); return 0u;
            case 0x80064F30u: sub_80064F30(0u, 0u, 0u); return 0u;
            case 0x800650B0u: sub_800650B0(0u, 0u, 0u); return 0u;
            case 0x80064C10u: sub_80064C10(0u, 0u, 0u); return 0u;
            case 0x80064C58u: sub_80064C58(va_arg(arguments, uint32), 0u, 0u); return 0u;
            case 0x80064CCCu: sub_80064CCC(va_arg(arguments, uint32), 0u, 0u); return 0u;
            case 0x80064E08u: sub_80064E08(0u, 0u, 0u); return 0u;
            case 0x80065108u: sub_80065108(va_arg(arguments, uint32), 0u, 0u); return 0u;
            case 0x80064658u: for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
                sub_80064658(a[0], a[1], a[2]); return 0u;
            case 0x80064858u: a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
                level2p_sub_80064858(a[0], a[1], 0u); return 0u;
            case 0x80064EA0u: sub_80064EA0(0u, 0u, 0u); return 0u;
            case 0x80064F88u: sub_80064F88(0u, 0u, 0u); return 0u;
            case 0x80064FC8u: sub_80064FC8(0u, 0u, 0u); return 0u;
            case 0x80065008u: sub_80065008(0u, 0u, 0u); return 0u;
            case 0x80065070u: sub_80065070(0u, 0u, 0u); return 0u;
            case 0x8006517Cu: sub_8006517C(0u, 0u, 0u); return 0u;
            case 0x8006520Cu: sub_8006520C(0u, 0u, 0u); return 0u;
            }
            return level2p_dispatch_native(address);
        }
        if (overlay_kind != 1) runtime_error("Unknown native overlay kind", address);
        switch (address) {
        case 0x800698F0u: sub_800698F0(va_arg(arguments, uint32)); return 0u;
        case 0x80069968u: sub_80069968(va_arg(arguments, uint32)); return 0u;
        case 0x80069A08u: sub_80069A08(va_arg(arguments, uint32)); return 0u;
        case 0x80069F6Cu: sub_80069F6C(); return 0u;
        case 0x80069ACCu: sub_80069ACC(); return 0u;
        case 0x80069B14u: sub_80069B14(va_arg(arguments, uint32)); return 0u;
        case 0x80069B88u: sub_80069B88(va_arg(arguments, uint32)); return 0u;
        case 0x80069CC4u: sub_80069CC4(); return 0u;
        case 0x80069FC4u: sub_80069FC4(va_arg(arguments, uint32)); return 0u;
        case 0x80069D5Cu: sub_80069D5C(); return 0u;
        case 0x80069E44u: sub_80069E44(); return 0u;
        case 0x80069E84u: sub_80069E84(); return 0u;
        case 0x80069EC4u: sub_80069EC4(); return 0u;
        case 0x80069F2Cu: sub_80069F2C(); return 0u;
        case 0x8006A038u: sub_8006A038(); return 0u;
        case 0x8006A0C8u: sub_8006A0C8(); return 0u;
        case 0x8006A184u: sub_8006A184(va_arg(arguments, uint32)); return 0u;
        case 0x80064374u: return level_sub_80064374();
        case 0x8004A634u: level_sub_8004A634(); return 0u;
        case 0x80061598u: sub_80061598(); return 0u;
        case 0x8004943Cu: return level_sub_8004943C();
        case 0x800640B4u: sub_800640B4(); return 0u;
        case 0x8008B3D4u: return sub_8008B3D4();
        case 0x8006B894u: level_sub_8006B894(); return 0u;
        case 0x80090D38u: level_sub_80090D38(); return 0u;
        case 0x8006240Cu: sub_8006240C(); return 0u;
        case 0x80061E14u: level_sub_80061E14(); return 0u;
        case 0x800616D4u: sub_800616D4(); return 0u;
        case 0x800625BCu: return sub_800625BC();
        case 0x8003EC04u: level_sub_8003EC04(); return 0u;
        case 0x8005898Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_8005898C(a[1]);
        case 0x800563F0u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800563F0(a[0], a[1]);
        case 0x80045A78u:
            for (i = 0u; i < 14u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80045A78(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13]);
        case 0x8006D670u:
            return level_sub_8006D670();
        case 0x8008EEF0u:
            return level_sub_8008EEF0();
        case 0x8008ED30u:
            return sub_8008ED30();
        case 0x8005A574u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005A574(a[0], a[1], a[2]);
        case 0x8005BC74u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005BC74(a[0], a[1], a[2]);
        case 0x8005BD70u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005BD70(a[1]);
        case 0x8005BF94u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005BF94(a[0], a[1]);
        case 0x80055628u:
            a[0] = va_arg(arguments, uint32);
            sub_80055628(a[0]); return 0u;
        case 0x80055528u:
            a[0] = va_arg(arguments, uint32);
            sub_80055528(a[0]); return 0u;
        case 0x8005163Cu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8005163C(a[0], a[1], a[2], a[3]); return 0u;
        case 0x80055198u:
            a[0] = va_arg(arguments, uint32);
            sub_80055198(a[0]); return 0u;
        case 0x80052AF4u:
            a[0] = va_arg(arguments, uint32);
            sub_80052AF4(a[0]); return 0u;
        case 0x8005BF2Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005BF2C(a[0], a[1], a[2]);
        case 0x8005AC00u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005AC00(a[0], a[1], a[2]);
        case 0x800599E4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800599E4(a[0], a[1], a[2]);
        case 0x80072704u:
            a[0] = va_arg(arguments, uint32);
            return level_sub_80072704(a[0]);
        case 0x800730D4u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800730D4(a[0], a[1]);
        case 0x800563E8u:
            sub_800563E8(); return 0u;
        case 0x80040DF4u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80040DF4(a[0]); return 0u;
        case 0x80040A0Cu:
            a[0] = va_arg(arguments, uint32);
            level_sub_80040A0C(a[0]); return 0u;
        case 0x80040180u:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80040180(a[0], a[1], a[2], a[3], a[4]); return 0u;
        case 0x8004CBC8u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004CBC8(a[0], a[1], a[2], a[3]);
        case 0x8005608Cu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8005608C(a[0], a[1]); return 0u;
        case 0x80082CA8u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80082CA8(a[0], a[1], a[2]);
        case 0x80050E08u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_80050E08(a[0], a[1], a[2]); return 0u;
        case 0x8005081Cu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8005081C(a[0], a[1], a[2], a[3]); return 0u;
        case 0x8006D4DCu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8006D4DC(a[0], a[1]); return 0u;
        case 0x8006D460u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8006D460(a[0], a[1]); return 0u;
        case 0x8006D398u:
            a[0] = va_arg(arguments, uint32);
            level_sub_8006D398(a[0]); return 0u;
        case 0x80081CDCu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80081CDC(a[0], a[1], a[2], a[3], a[4] ? (sint32 *)psx_addr(a[4], sizeof(sint32)) : 0);
        case 0x80056250u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80056250(a[0], a[1]);
        case 0x8003FFA4u:
            a[0] = va_arg(arguments, uint32);
            return level_sub_8003FFA4(a[0]);
        case 0x80058420u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80058420(a[0], a[1], a[2]);
        case 0x80045084u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80045084(a[0], a[1]); return 0u;
        case 0x8004CDB0u:
            a[0] = va_arg(arguments, uint32);
            sub_8004CDB0(a[0]); return 0u;
        case 0x8006B854u:
            a[0] = va_arg(arguments, uint32);
            level_sub_8006B854(a[0]); return 0u;
        case 0x8006DCA0u:
            a[0] = va_arg(arguments, uint32);
            level_sub_8006DCA0(a[0]); return 0u;
        case 0x80087FA0u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80087FA0(a[0]); return 0u;
        case 0x80043284u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80043284(a[0], a[1]);
        case 0x8004E614u:
            a[0] = va_arg(arguments, uint32);
            return sub_8004E614(a[0]);
        case 0x8004DE80u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8004DE80(a[0], a[1], a[2]); return 0u;
        case 0x80073BA8u:
            for (i = 0u; i < 15u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80073BA8(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14]);
        case 0x80043140u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80043140(a[0]); return 0u;
        case 0x80044BE4u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80044BE4(a[0]); return 0u;
        case 0x8006F7BCu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8006F7BC(a[0], a[1]); return 0u;
        case 0x800732F8u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800732F8(a[0], a[1]); return 0u;
        case 0x8008D9D8u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8008D9D8(a[0], a[1], a[2]); return 0u;
        case 0x800701DCu:
            a[0] = va_arg(arguments, uint32);
            level_sub_800701DC(a[0]); return 0u;
        case 0x80073B08u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80073B08(a[0]); return 0u;
        case 0x80073960u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80073960(a[0], a[1]);
        case 0x80078BCCu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80078BCC(a[0], a[1], a[2], a[3]);
        case 0x800798ACu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800798AC(a[0], a[1]); return 0u;
        case 0x800705ECu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800705EC(a[0], a[1], a[2], a[3], a[4]);
        case 0x800702E0u:
            for (i = 0u; i < 13u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800702E0(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12]);
        case 0x8004E354u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004E354(a[0], a[1]);
        case 0x8005C210u:
        case 0x80059E40u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            if (address == 0x80059E40u) return sub_80059E40(a[0], a[1], a[2]);
            return sub_8005C210(a[0], a[1], a[2]);
        case 0x8005CB00u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8005CB00(a[0], a[1], a[2]); return 0u;
        case 0x8005B23Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005B23C(a[0], a[1], a[2]);
        case 0x80040F48u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80040F48(a[0], a[1], a[2], a[3]);
        case 0x8004E01Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8004E01C(a[0], a[1], a[2]); return 0u;
        case 0x8004E1B8u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8004E1B8(a[0], a[1], a[2]); return 0u;
        case 0x80044470u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80044470(a[0]); return 0u;
        case 0x80044B0Cu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80044B0C(a[0], a[1]); return 0u;
        case 0x8004492Cu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8004492C(a[0], a[1]); return 0u;
        case 0x8006E058u:
            for (i = 0u; i < 11u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006E058(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10]);
        case 0x8004CD90u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004CD90(a[0], a[1], a[2], a[3]);
        case 0x80088040u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80088040(a[0], a[1], a[2]);
        case 0x8004D8DCu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8004D8DC(a[0], a[1], a[2], a[3], a[4]); return 0u;
        case 0x8004572Cu:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8004572C(a[0], a[1], a[2], a[3], a[4], a[5], a[6]); return 0u;
        case 0x80044D18u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80044D18(a[0], a[1], a[2], a[3]); return 0u;
        case 0x8006D6A0u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006D6A0(a[0], a[1]);
        case 0x800451B0u:
            for (i = 0u; i < 9u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800451B0(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]); return 0u;
        case 0x8004532Cu:
            for (i = 0u; i < 18u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8004532C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15], a[16], a[17]);
        case 0x8005AB04u:
            a[0] = va_arg(arguments, uint32);
            sub_8005AB04(a[0]); return 0u;
        case 0x8005ABA0u:
            a[0] = va_arg(arguments, uint32);
            sub_8005ABA0(a[0]); return 0u;
        case 0x8005ABECu:
            a[0] = va_arg(arguments, uint32);
            sub_8005ABEC(a[0]); return 0u;
        case 0x80057C24u:
            a[0] = va_arg(arguments, uint32);
            return (uint32)sub_80057C24(a[0]);
        case 0x80057C8Cu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)sub_80057C8C(a[0], a[1]);
        case 0x8005A0C8u:
            for (i = 0u; i < 6u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8005A0C8(a[0], a[1], a[2], a[3], a[4], a[5]);
        case 0x80056E40u:
            a[0] = va_arg(arguments, uint32);
            return (uint32)sub_80056E40(a[0]);
        case 0x80056EB4u:
            a[0] = va_arg(arguments, uint32);
            return (uint32)sub_80056EB4(a[0]);
        case 0x80056EA0u:
            a[0] = va_arg(arguments, uint32);
            return sub_80056EA0(a[0]);
        case 0x8006D600u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006D600(a[0], a[1]);
        case 0x8006A570u:
            a[0] = va_arg(arguments, uint32);
            sub_8006A570(a[0]); return 0u;
        case 0x8006A3BCu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006A3BC(a[0], a[1]);
        case 0x80078350u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80078350(a[0], a[1], a[2], a[3]);
        case 0x80050720u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80050720(a[0], a[1]);
        case 0x8008406Cu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8008406C(a[0], a[1]); return 0u;
        case 0x80083F64u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80083F64(a[0], a[1]); return 0u;
        case 0x80083FE8u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80083FE8(a[0], a[1]); return 0u;
        case 0x80074DC4u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80074DC4(a[0]); return 0u;
        case 0x80059500u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80059500(a[0], a[1], a[2]);
        case 0x8008E354u:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008E354(a[0], a[1], a[2], a[3], a[4]);
        case 0x8008DABCu:
            for (i = 0u; i < 6u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008DABC(a[0], a[1], a[2], a[3], a[4], a[5]);
        case 0x80044E0Cu:
            for (i = 0u; i < 9u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80044E0C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]); return 0u;
        case 0x8003DC10u: return level_sub_8003DC10(va_arg(arguments, uint32));
        case 0x8003EC78u:
        case 0x8003ECE4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            if (address == 0x8003EC78u) return level_sub_8003EC78(a[0], a[1], a[2]);
            return level_sub_8003ECE4(a[0], a[1], a[2]);
        case 0x8003EACCu:
        case 0x8003EF5Cu:
        case 0x8003E3F0u:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            if (address == 0x8003E3F0u) return level_sub_8003E3F0(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
            if (address == 0x8003EACCu) return level_sub_8003EACC(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
            return level_sub_8003EF5C(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
        case 0x800662ECu: return sub_800662EC();
        case 0x800663B8u: return sub_800663B8();
        case 0x80075034u: level_sub_80075034(); return 0u;
        case 0x80062358u: sub_80062358(); return 0u;
        case 0x80087308u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_80087308(a[0], a[1]);
        case 0x80086B20u: level_sub_80086B20(va_arg(arguments, uint32)); return 0u;
        case 0x80087078u: level_sub_80087078(); return 0u;
        case 0x8006A8FCu: return level_sub_8006A8FC(va_arg(arguments, uint32));
        case 0x80087080u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            a[2] = va_arg(arguments, uint32);
            level_sub_80087080(a[0], a[1], a[2]); return 0u;
        case 0x80053E68u: return sub_80053E68();
        case 0x8006B5B8u:
            for (i = 0u; i < 8u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006B5B8(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
        case 0x80049540u: return level_sub_80049540(va_arg(arguments, uint32));
        case 0x80049444u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_80049444(a[0], a[1]);
        case 0x8006D930u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8006D930(a[0], a[1]); return 0u;
        case 0x8006B350u: level_sub_8006B350(va_arg(arguments, uint32)); return 0u;
        case 0x8006D84Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8006D84C(a[0], a[1]);
        case 0x8005D104u: sub_8005D104(va_arg(arguments, uint32)); return 0u;
        case 0x8007529Cu: return level_sub_8007529C(va_arg(arguments, uint32));
        case 0x80075120u: level_sub_80075120(va_arg(arguments, uint32)); return 0u;
        case 0x800751B4u: level_sub_800751B4(va_arg(arguments, uint32)); return 0u;
        case 0x800751D0u: level_sub_800751D0(va_arg(arguments, uint32)); return 0u;
        case 0x800751ECu: level_sub_800751EC(va_arg(arguments, uint32)); return 0u;
        case 0x80086F98u: level_sub_80086F98(va_arg(arguments, uint32)); return 0u;
        case 0x8007540Cu: return level_sub_8007540C(va_arg(arguments, uint32));
        case 0x80066108u: return sub_80066108();
        case 0x80066790u: return sub_80066790();
        case 0x8006685Cu: sub_8006685C(); return 0u;
        case 0x80087294u: level_sub_80087294(); return 0u;
        case 0x8004787Cu: return level_sub_8004787C();
        case 0x800476E8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_800476E8(a[0], a[1]);
        case 0x8004770Cu: level_sub_8004770C(va_arg(arguments, uint32)); return 0u;
        case 0x8006A76Cu: sub_8006A76C(va_arg(arguments, uint32)); return 0u;
        case 0x8008CFE8u: return level_sub_8008CFE8(va_arg(arguments, uint32));
        case 0x8008CDF4u: return level_sub_8008CDF4(va_arg(arguments, uint32));
        case 0x8003F454u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8003F454(a[0], (sint32)a[1], a[2], a[3]);
        case 0x8003F8F0u: level_sub_8003F8F0(va_arg(arguments, uint32)); return 0u;
        case 0x8004C64Cu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8004C64C(a[0], a[1], (sint32)a[2], (sint32)a[3], (sint32)a[4]); return 0u;
        case 0x8005D18Cu:
            for (i = 0u; i < 6u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005D18C(a[0], a[1], a[2], a[3], a[4], a[5]);
        case 0x800590B4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800590B4(a[0], a[1], a[2]);
        case 0x80059C88u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80059C88(a[0], a[1], a[2]);
        case 0x80059218u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80059218(a[0], a[1], a[2]);
        case 0x80046C38u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80046C38(a[0], a[1], a[2], a[3]); return 0u;
        case 0x8004760Cu:
            level_sub_8004760C(va_arg(arguments, uint32)); return 0u;
        case 0x8006D574u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8006D574(a[0], a[1]);
        case 0x80061168u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_80061168(a[0], a[1]);
        case 0x8007BD68u: return level_sub_8007BD68();
        case 0x8007BD1Cu:
            level_sub_8007BD1C(va_arg(arguments, uint32)); return 0u;
        case 0x80058C38u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80058C38(a[0], a[1]);
        case 0x80058C58u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80058C58(a[0], a[1]);
        case 0x80058C78u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_80058C78(a[0], a[1]);
        case 0x80058F84u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80058F84(a[0], a[1], a[2]);
        case 0x800594ACu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800594AC(a[0], a[1], a[2]);
        case 0x8008DAA8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8008DAA8(a[0], a[1]); return 0u;
        case 0x800589E8u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800589E8(a[0], a[1], a[2]);
        case 0x80057D9Cu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80057D9C(a[0], a[1]);
        case 0x8003F1F8u:
            level_sub_8003F1F8(va_arg(arguments, uint32)); return 0u;
        case 0x800665BCu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_800665BC(a[0], a[1]); return 0u;
        case 0x800664A0u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800664A0(a[0], a[1], a[2]); return 0u;
        case 0x8006602Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_8006602C(a[0], a[1]);
        case 0x8006D8ACu: return sub_8006D8AC(va_arg(arguments, uint32));
        case 0x8006D898u: return sub_8006D898(va_arg(arguments, uint32));
        case 0x800694C8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_800694C8(a[0], a[1]);
        case 0x800672E0u:
            level_sub_800672E0(va_arg(arguments, uint32)); return 0u;
        case 0x80064858u:
            sub_80064858(va_arg(arguments, uint32)); return 0u;
        case 0x80066000u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80066000(a[0], a[1], a[2]);
        case 0x80069514u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_80069514(a[0], a[1], a[2]); return 0u;
        case 0x8006692Cu:
            for (i = 0u; i < 9u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8006692C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]);
        case 0x80066C14u:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80066C14(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
        case 0x80066894u: return sub_80066894();
        case 0x80074AD8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80074AD8(a[0], a[1]); return 0u;
        case 0x8007BC0Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8007BC0C(a[0], a[1]); return 0u;
        case 0x8007BADCu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8007BADC(a[0], a[1], a[2]); return 0u;
        case 0x8007A050u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8007A050(a[0], a[1], a[2]); return 0u;
        case 0x80076240u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80076240(a[0], a[1], a[2]);
        case 0x800756D8u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800756D8(a[0], a[1], a[2], a[3]); return 0u;
        case 0x80075C6Cu:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80075C6C(a[0], a[1], a[2], a[3], a[4], a[5], a[6]); return 0u;
        case 0x80075810u:
            for (i = 0u; i < 9u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80075810(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]); return 0u;
        case 0x800759A4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800759A4(a[0], a[1], a[2]); return 0u;
        case 0x80076094u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80076094(a[0], a[1]); return 0u;
        case 0x80075D1Cu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80075D1C(a[0], a[1], a[2], a[3]); return 0u;
        case 0x800758B4u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800758B4(a[0], a[1], a[2], a[3]); return 0u;
        case 0x80076118u:
            level_sub_80076118(va_arg(arguments, uint32)); return 0u;
        case 0x800760C8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_800760C8(a[0], a[1]); return 0u;
        case 0x80076160u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80076160(a[0], a[1]); return 0u;
        case 0x800469E0u: level_sub_800469E0(); return 0u;
        case 0x8007555Cu: return level_sub_8007555C(va_arg(arguments, uint32));
        case 0x8007BA20u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8007BA20(a[0], a[1]);
        case 0x80046874u: level_sub_80046874(va_arg(arguments, uint32)); return 0u;
        case 0x80046574u: level_sub_80046574(va_arg(arguments, uint32)); return 0u;
        case 0x800467ECu: level_sub_800467EC(va_arg(arguments, uint32)); return 0u;
        case 0x80046700u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80046700(a[0], (sint32)a[1], a[2], a[3]); return 0u;
        case 0x8008AB48u: level_sub_8008AB48(); return 0u;
        case 0x80049A9Cu: level_sub_80049A9C(); return 0u;
        case 0x80066290u: sub_80066290(); return 0u;
        case 0x80041AA0u: return (uint32)level_sub_80041AA0();
        case 0x80069D04u: sub_80069D04(); return 0u;
        case 0x80069DECu: sub_80069DEC(); return 0u;
        case 0x80069A74u: sub_80069A74(); return 0u;
        case 0x80052D70u: sub_80052D70(va_arg(arguments, uint32)); return 0u;
        case 0x8007505Cu: level_sub_8007505C(va_arg(arguments, uint32)); return 0u;
        case 0x80074C54u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_80074C54(a[0], a[1]);
        case 0x80074CE8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_80074CE8(a[0], a[1]);
        case 0x80083960u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80083960(a[0], a[1], a[2]);
        case 0x800833A0u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800833A0(a[0], a[1], a[2], a[3]);
        case 0x8008335Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8008335C(a[0], a[1], a[2]); return 0u;
        case 0x800830B0u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800830B0(a[0], a[1], a[2], a[3]); return 0u;
        case 0x80060474u:
        case 0x800603DCu:
        case 0x8005FC00u:
        case 0x8005FDCCu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            if (address == 0x80060474u) return (uint32)level_sub_80060474(a[0], a[1]);
            if (address == 0x800603DCu) return (uint32)level_sub_800603DC(a[0], a[1]);
            if (address == 0x8005FC00u) return sub_8005FC00(a[0], a[1]);
            return (uint32)sub_8005FDCC(a[0], a[1]);
        case 0x8005FB20u: sub_8005FB20(); return 0u;
        case 0x80088170u: level_sub_80088170(); return 0u;
        case 0x8004F700u: return sub_8004F700();
        case 0x8008A580u: level_sub_8008A580(); return 0u;
        case 0x8008EAC8u: level_sub_8008EAC8(); return 0u;
        case 0x8004DE3Cu: level_sub_8004DE3C(); return 0u;
        case 0x8006BA20u: level_sub_8006BA20(va_arg(arguments, uint32)); return 0u;
        case 0x800473DCu: level_sub_800473DC(va_arg(arguments, uint32)); return 0u;
        case 0x800479D8u: { uint32 object = va_arg(arguments, uint32), target = va_arg(arguments, uint32); level_sub_800479D8(object, target); return 0u; }
        case 0x800482A4u: { uint32 object = va_arg(arguments, uint32), target = va_arg(arguments, uint32); level_sub_800482A4(object, target); return 0u; }
        case 0x8004D43Cu: sub_8004D43C(va_arg(arguments, uint32)); return 0u;
        case 0x8004913Cu: level_sub_8004913C(va_arg(arguments, uint32)); return 0u;
        case 0x8004F488u: sub_8004F488(va_arg(arguments, uint32)); return 0u;
        case 0x80053C00u: sub_80053C00(va_arg(arguments, uint32)); return 0u;
        case 0x8007A6B0u: level_sub_8007A6B0(va_arg(arguments, uint32)); return 0u;
        case 0x8007F300u: { uint32 object = va_arg(arguments, uint32), controller = va_arg(arguments, uint32); level_sub_8007F300(object, controller); return 0u; }
        case 0x8007E034u: { uint32 object = va_arg(arguments, uint32), state = va_arg(arguments, uint32); level_sub_8007E034(object, state); return 0u; }
        case 0x8006C83Cu: return level_sub_8006C83C(va_arg(arguments, uint32));
        case 0x80078F60u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)level_sub_80078F60(a[0], a[1], a[2], a[3]);
        case 0x80078A38u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80078A38(a[0], a[1], a[2]);
        case 0x80078AA4u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80078AA4(a[0], a[1], a[2], a[3]);
        case 0x80084400u:
            a[0] = va_arg(arguments, uint32);
            level_sub_80084400(a[0]); return 0u;
        case 0x800845A8u:
            a[0] = va_arg(arguments, uint32);
            level_sub_800845A8(a[0]); return 0u;
        case 0x8007B350u:
            a[0] = va_arg(arguments, uint32);
            level_sub_8007B350(a[0]); return 0u;
        case 0x8007D5C8u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8007D5C8(a[0], a[1], a[2], a[3]); return 0u;
        case 0x8006C08Cu:
            a[0] = va_arg(arguments, uint32);
            level_sub_8006C08C(a[0]); return 0u;
        case 0x8005F5A0u:
            a[0] = va_arg(arguments, uint32);
            sub_8005F5A0(a[0]); return 0u;
        case 0x8005F69Cu:
            sub_8005F69C(); return 0u;
        case 0x80050548u:
            a[0] = va_arg(arguments, uint32);
            sub_80050548(a[0]); return 0u;
        case 0x800503D4u:
            sub_800503D4(); return 0u;
        case 0x80053B8Cu:
            a[0] = va_arg(arguments, uint32);
            sub_80053B8C(a[0]); return 0u;
        case 0x80053BD4u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80053BD4(a[0], (uint32 *)psx_addr(a[1], sizeof(uint32)));
        case 0x80053BF4u:
            a[0] = va_arg(arguments, uint32);
            sub_80053BF4(a[0]); return 0u;
        case 0x80088280u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80088280(a[0], a[1], a[2]); return 0u;
        case 0x80088368u:
            a[0] = va_arg(arguments, uint32);
            return level_sub_80088368(a[0]);
        case 0x80089A0Cu:
            a[0] = va_arg(arguments, uint32);
            level_sub_80089A0C(a[0]); return 0u;
        case 0x800787C0u:
            for (i = 0u; i < 10u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)level_sub_800787C0(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]);
        case 0x8007848Cu:
            for (i = 0u; i < 14u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)level_sub_8007848C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13]);
        case 0x80083D30u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80083D30(a[0], a[1], a[2]);
        case 0x800840E0u:
            a[0] = va_arg(arguments, uint32); level_sub_800840E0(a[0]); return 0u;
        case 0x80083EF0u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80083EF0(a[0], a[1]); return 0u;
        case 0x80083DE8u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80083DE8(a[0], a[1]); return 0u;
        case 0x80074E10u:
            a[0] = va_arg(arguments, uint32); level_sub_80074E10(a[0]); return 0u;
        case 0x800662CCu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800662CC(a[0], a[1], a[2], a[3]);
        case 0x80066EA0u:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80066EA0(a[0], a[1], a[2], a[3], a[4]);
        case 0x8005359Cu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005359C(a[0], a[1], a[2], a[3], a[4]);
        case 0x800670E8u:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800670E8(a[0], a[1], a[2], a[3], a[4]);
        case 0x80064870u:
            return sub_80064870(va_arg(arguments, uint32));
        case 0x8004CB18u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004CB18(a[0], a[1]);
        case 0x800830BCu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800830BC(a[0], a[1]);
        case 0x8005F60Cu:
            sub_8005F60C(va_arg(arguments, uint32)); return 0u;
        case 0x8004301Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8004301C(a[0], a[1], a[2]); return 0u;
        case 0x80042524u: level_sub_80042524(va_arg(arguments, uint32)); return 0u;
        case 0x8006B89Cu: level_sub_8006B89C(va_arg(arguments, uint32)); return 0u;
        case 0x8006DA50u: level_sub_8006DA50(va_arg(arguments, uint32)); return 0u;
        case 0x8006A318u: sub_8006A318(va_arg(arguments, uint32)); return 0u;
        case 0x8006A37Cu: sub_8006A37C(va_arg(arguments, uint32)); return 0u;
        case 0x80066918u: sub_80066918(va_arg(arguments, uint32)); return 0u;
        case 0x800665FCu:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            sub_800665FC(a[0], a[1]); return 0u;
        case 0x8007C030u:
            for (i = 0u; i < 2u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8007C030(a[0], a[1]);
        case 0x8004B6DCu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8004B6DC(a[0], a[1], a[2], a[3]);
        case 0x8004C990u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004C990(a[0], a[1], a[2], a[3]);
        case 0x80088A5Cu: level_sub_80088A5C(va_arg(arguments, uint32)); return 0u;
        case 0x8006C714u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8006C714(a[0], a[1]); return 0u;
        case 0x80046DD4u: level_sub_80046DD4(va_arg(arguments, uint32)); return 0u;
        case 0x8004F670u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8004F670(a[0], a[1]); return 0u;
        case 0x80053C20u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_80053C20(a[0], a[1]); return 0u;
        case 0x80060AFCu: sub_80060AFC(va_arg(arguments, uint32)); return 0u;
        case 0x80060924u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_80060924(a[0], a[1]);
        case 0x8008CBE4u: return level_sub_8008CBE4(va_arg(arguments, uint32));
        case 0x8008D850u: sub_8008D850(va_arg(arguments, uint32)); return 0u;
        case 0x8008BF00u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008BF00(a[0], a[1], a[2], a[3]);
        case 0x8008B3E8u: level_sub_8008B3E8(va_arg(arguments, uint32)); return 0u;
        case 0x8008C0C8u: level_sub_8008C0C8(); return 0u;
        case 0x8007B8F4u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8007B8F4(a[0], a[1]); return 0u;
        case 0x8006DD54u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8006DD54(a[0], a[1]); return 0u;
        case 0x8006A5B4u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8006A5B4(a[0], a[1]); return 0u;
        case 0x8006D2E4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8006D2E4(a[0], a[1], a[2]); return 0u;
        case 0x8008D660u: level_sub_8008D660(va_arg(arguments, uint32)); return 0u;
        case 0x800824D0u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_800824D0(a[0], a[1], a[2], a[3]);
        case 0x80082948u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80082948(a[0], a[1], a[2], a[3]);
        case 0x80080DD4u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80080DD4(a[0], a[1], a[2], a[3]);
        case 0x8007CAF8u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8007CAF8(a[0], a[1], a[2]); return 0u;
        case 0x800504F8u: sub_800504F8(); return 0u;
        case 0x800504A0u: sub_800504A0(); return 0u;
        case 0x80090B80u: level_sub_80090B80(); return 0u;
        case 0x80090A30u: level_sub_80090A30(); return 0u;
        case 0x80090AECu: level_sub_80090AEC(); return 0u;
        case 0x80066318u: return sub_80066318();
        case 0x8006A204u: return sub_8006A204(va_arg(arguments, uint32));
        case 0x8004137Cu: level_sub_8004137C(); return 0u;
        case 0x8005D138u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_8005D138(a[0], a[1]);
        case 0x80059F38u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80059F38(a[0], a[1], a[2]);
        case 0x80059C2Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_80059C2C(a[1]);
        case 0x8007B4B8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8007B4B8(a[0], a[1]);
        case 0x80054100u: sub_80054100(); return 0u;
        case 0x800540C8u: return sub_800540C8(va_arg(arguments, uint32));
        case 0x80054238u: return sub_80054238(va_arg(arguments, uint32));
        case 0x80054298u: sub_80054298(); return 0u;
        case 0x8005439Cu: sub_8005439C(); return 0u;
        case 0x8006DA88u: level_sub_8006DA88(); return 0u;
        case 0x80074F9Cu: return level_sub_80074F9C();
        case 0x80080480u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80080480(a[0], (sint32 *)psx_addr(a[1], sizeof(sint32)), a[2]);
        case 0x8008080Cu:
            for (i = 0u; i < 6u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8008080C(a[0], a[1], a[2], a[3], a[4] ? (sint32 *)psx_addr(a[4], sizeof(sint32)) : 0, a[5]);
        case 0x8008E5B0u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8008E5B0(a[0], a[1]);
        case 0x8008E9DCu: return level_sub_8008E9DC(va_arg(arguments, uint32));
        case 0x800460F4u: return level_sub_800460F4(va_arg(arguments, uint32));
        case 0x80046A88u: level_sub_80046A88(va_arg(arguments, uint32)); return 0u;
        case 0x8005959Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005959C(a[0], a[1], a[2]);
        case 0x80058734u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80058734(a[0], a[1], a[2]);
        case 0x80046B2Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_80046B2C(a[0], a[1]);
        case 0x80061350u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return sub_80061350(a[0], a[1]);
        case 0x8006D6F0u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8006D6F0(a[0], a[1]);
        case 0x80069714u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_80069714(a[0], a[1]); return 0u;
        case 0x8008019Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8008019C(a[0], a[1]); return 0u;
        case 0x8004E8FCu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8004E8FC(a[0], a[1]); return 0u;
        case 0x8008BFFCu:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8008BFFC(a[0], a[1], a[2], a[3], a[4], a[5], a[6]); return 0u;
        case 0x8008CB58u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8008CB58(a[0], a[1]);
        case 0x8008CB10u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008CB10(a[0], a[1], a[2]);
        case 0x8008C9F0u:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008C9F0(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
        case 0x8008C964u:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008C964(a[0], a[1], a[2], a[3], a[4]);
        case 0x80086634u: sub_80086634(va_arg(arguments, uint32)); return 0u;
        case 0x80085648u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80085648(a[0], a[1]); return 0u;
        case 0x8008492Cu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8008492C(a[0], a[1], a[2], a[3]);
        case 0x800847CCu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800847CC(a[0], a[1], a[2]);
        case 0x8008DA98u: sub_8008DA98(); return 0u;
        case 0x80084718u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            sub_80084718(a[0], a[1], a[2], a[3]); return 0u;
        case 0x80064550u: sub_80064550(); return 0u;
        case 0x8005F86Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)sub_8005F86C(a[0], a[1], a[2]);
        case 0x8005F3E8u:
            for (i = 0u; i < 16u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005F3E8(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15]);
        case 0x800776C0u:
            for (i = 0u; i < 8u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_800776C0(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
        case 0x8007711Cu:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8007711C(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
        case 0x800770A8u: level_sub_800770A8(); return 0u;
        case 0x80078E2Cu:
            for (i = 0u; i < 10u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)level_sub_80078E2C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]);
        case 0x80078D1Cu:
            for (i = 0u; i < 8u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)level_sub_80078D1C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
        case 0x80078C4Cu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80078C4C(a[0], a[1], a[2], a[3], a[4]); return 0u;
        case 0x8006C808u: level_sub_8006C808(va_arg(arguments, uint32)); return 0u;
        case 0x8006A870u: { uint32 object = va_arg(arguments, uint32), matrix = va_arg(arguments, uint32); level_sub_8006A870(object, matrix); return 0u; }
        case 0x8008D918u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8008D918(a[0], a[1], a[2], a[3]); return 0u;
        case 0x800760ACu: return level_sub_800760AC(va_arg(arguments, uint32));
        case 0x8004D590u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004D590(a[0], a[1], a[2], a[3]);
        case 0x800759ECu: { uint32 controller = va_arg(arguments, uint32), axis = va_arg(arguments, uint32); return level_sub_800759EC(controller, axis); }
        case 0x80075A30u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80075A30(a[0], a[1], a[2]);
        case 0x80075FB4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_80075FB4(a[0], a[1], a[2]);
        case 0x80076008u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80076008(a[0], a[1], a[2], a[3]);
        case 0x80075118u: level_sub_80075118(va_arg(arguments, uint32)); return 0u;
        case 0x8007570Cu: { uint32 controller = va_arg(arguments, uint32), action = va_arg(arguments, uint32); return level_sub_8007570C(controller, action); }
        case 0x80075778u: { uint32 controller = va_arg(arguments, uint32), action = va_arg(arguments, uint32); return level_sub_80075778(controller, action); }
        case 0x80053AC0u: sub_80053AC0(); return 0u;
        case 0x80082E88u: level_sub_80082E88(va_arg(arguments, uint32)); return 0u;
        case 0x8006B8F0u: level_sub_8006B8F0(va_arg(arguments, uint32)); return 0u;
        case 0x8008D0CCu: level_sub_8008D0CC(va_arg(arguments, uint32)); return 0u;
        case 0x8008D604u: level_sub_8008D604(va_arg(arguments, uint32)); return 0u;
        case 0x8008CCC8u: { uint32 input = va_arg(arguments, uint32), output = va_arg(arguments, uint32); level_sub_8008CCC8(input, output); return 0u; }
        case 0x8008CE28u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8008CE28(a[0], a[1], a[2], a[3]); return 0u;
        case 0x80048EECu: { uint32 view = va_arg(arguments, uint32), object = va_arg(arguments, uint32); level_sub_80048EEC(view, object); return 0u; }
        case 0x8004CEE4u:
            for (i = 0u; i < 6u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8004CEE4(a[0], a[1], a[2], a[3], a[4], a[5]); return 0u;
        case 0x80046C64u: level_sub_80046C64(va_arg(arguments, uint32)); return 0u;
        case 0x80052C38u: sub_80052C38(); return 0u;
        case 0x8004A828u: level_sub_8004A828(va_arg(arguments, uint32)); return 0u;
        case 0x8004D974u: sub_8004D974(); return 0u;
        case 0x8004D670u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
            return sub_8004D670(a[0], a[1], a[2]);
        case 0x8004D694u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
            a[3] = va_arg(arguments, uint32); a[4] = va_arg(arguments, uint32);
            return sub_8004D694(a[0], a[1], a[2], a[3], a[4]);
        case 0x8004D7DCu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8004D7DC(a[0], a[1]); return 0u;
        case 0x8008C850u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8008C850(a[0], a[1]); return 0u;
        case 0x8008C514u:
        case 0x8003F1B8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            if (address == 0x8008C514u) return level_sub_8008C514(a[0], a[1]);
            return level_sub_8003F1B8(a[0], a[1]);
        case 0x8003EB44u: return level_sub_8003EB44(va_arg(arguments, uint32));
        case 0x800545D8u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_800545D8(a[0], a[1], a[2]); return 0u;
        case 0x80049AC4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_80049AC4(a[0], a[1], a[2]);
        case 0x8006028Cu:
        case 0x8005FB94u:
        case 0x80060138u:
        case 0x80060034u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            if (address == 0x8006028Cu) return (uint32)level_sub_8006028C(a[0], a[1], a[2]);
            if (address == 0x8005FB94u) return sub_8005FB94((sint32)a[0], (sint32)a[1], a[2]);
            if (address == 0x80060138u) return (uint32)sub_80060138(a[0], a[1], a[2]);
            return (uint32)sub_80060034(a[0], a[1], a[2]);
        case 0x8005FEA0u:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)sub_8005FEA0(a[0], a[1], a[2], (sint32)a[3], a[4]);
        case 0x80074EE8u: level_sub_80074EE8(va_arg(arguments, uint32)); return 0u;
        case 0x8005372Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8005372C(a[0], a[1]); return 0u;
        case 0x80052DC4u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_80052DC4(a[0], a[1]); return 0u;
        case 0x80042AA4u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80042AA4(a[0], a[1], a[2], (sint32)a[3]); return 0u;
        case 0x800427F4u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_800427F4(a[0], a[1], a[2]); return 0u;
        case 0x80042998u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return (uint32)level_sub_80042998((sint32)a[0], (sint32)a[1]);
        case 0x80041CE8u:
            for (i = 0u; i < 11u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)level_sub_80041CE8(a[0], (sint32)a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10]);
        case 0x80041B04u:
            for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_80041B04((sint32)a[0], (sint32)a[1], a[2], (sint32)a[3], (sint32)a[4], a[5], a[6]); return 0u;
        case 0x8006B234u:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8006B234(a[0], a[1], a[2]); return 0u;
        case 0x8006B1C4u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006B1C4(a[0], a[1], a[2], a[3]);
        case 0x8004249Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_8004249C(a[0], a[1]); return 0u;
        case 0x8006DCACu:
            for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8006DCAC(a[0], a[1], a[2], a[3], a[4]); return 0u;
        case 0x8006D7D0u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8006D7D0(a[0], a[1]);
        case 0x8006E004u:
            for (i = 0u; i < 10u; ++i) a[i] = va_arg(arguments, uint32);
            level_sub_8006E004(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]); return 0u;
        case 0x8008A4F8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_8008A4F8(a[0], a[1]); return 0u;
        case 0x8006192Cu: sub_8006192C(); return 0u;
        case 0x80061A2Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_80061A2C(a[0], a[1]); return 0u;
        case 0x8003FBFCu: return level_sub_8003FBFC(va_arg(arguments, uint32));
        case 0x8007DD4Cu: level_sub_8007DD4C(va_arg(arguments, uint32)); return 0u;
        case 0x80080240u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80080240(a[0], a[1]); return 0u;
        case 0x80054554u: sub_80054554(va_arg(arguments, uint32)); return 0u;
        case 0x80088744u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80088744(a[0], a[1]); return 0u;
        case 0x8008A634u: level_sub_8008A634(); return 0u;
        case 0x80061D08u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            sub_80061D08(a[0], a[1]); return 0u;
        case 0x80074EA8u: level_sub_80074EA8(); return 0u;
        case 0x800540ACu: sub_800540AC(); return 0u;
        case 0x80054580u: sub_80054580(); return 0u;
        case 0x80075684u: level_sub_80075684(); return 0u;
        case 0x80075208u: level_sub_80075208(); return 0u;
        case 0x80061158u: sub_80061158(); return 0u;
        case 0x80052C18u: sub_80052C18(); return 0u;
        case 0x800888C4u: level_sub_800888C4(); return 0u;
        case 0x80088980u: level_sub_80088980(); return 0u;
        case 0x80061DE0u: sub_80061DE0(); return 0u;
        case 0x80053DB0u: sub_80053DB0(); return 0u;
        case 0x8004F748u:
            for (i = 0u; i < 11u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8004F748(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10]);
        case 0x8005F28Cu:
            for (i = 0u; i < 11u; ++i) a[i] = va_arg(arguments, uint32);
            return (uint32)sub_8005F28C(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10]);
        case 0x80079718u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80079718(a[0], (sint32)a[1]); return 0u;
        case 0x8005D148u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return sub_8005D148(a[0], a[1], a[2], a[3]);
        case 0x8005C97Cu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_8005C97C(a[0], a[1], a[2]); return 0u;
        case 0x8005CBA8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8005CBA8(a[0], a[1]);
        case 0x800754CCu: return level_sub_800754CC((sint32)va_arg(arguments, uint32));
        case 0x80074BB8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_80074BB8(a[0], a[1]);
        case 0x8006A910u: return level_sub_8006A910(va_arg(arguments, uint32));
        case 0x8006A96Cu:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            return level_sub_8006A96C(a[0], a[1], a[2], a[3]);
        case 0x800425C4u: level_sub_800425C4(va_arg(arguments, uint32)); return 0u;
        case 0x8007BE04u: level_sub_8007BE04(va_arg(arguments, uint32)); return 0u;
        case 0x80048DC8u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            a[2] = va_arg(arguments, uint32);
            level_sub_80048DC8(a[0], a[1], a[2]); return 0u;
        case 0x8006B834u: level_sub_8006B834(va_arg(arguments, uint32)); return 0u;
        case 0x80061130u: sub_80061130(); return 0u;
        case 0x800412E0u: level_sub_800412E0(); return 0u;
        case 0x8003F788u: return (uint32)level_sub_8003F788(va_arg(arguments, uint32));
        case 0x80086C9Cu: level_sub_80086C9C(va_arg(arguments, uint32)); return 0u;
        case 0x80086D18u: level_sub_80086D18(va_arg(arguments, uint32)); return 0u;
        case 0x80086D8Cu: level_sub_80086D8C(va_arg(arguments, uint32)); return 0u;
        case 0x80086E34u: level_sub_80086E34(va_arg(arguments, uint32)); return 0u;
        case 0x80086EB0u: level_sub_80086EB0(va_arg(arguments, uint32)); return 0u;
        case 0x80086F24u: level_sub_80086F24(va_arg(arguments, uint32)); return 0u;
        case 0x800418E4u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return (uint32)level_sub_800418E4(a[0], a[1]);
        case 0x8004270Cu:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            a[2] = va_arg(arguments, uint32);
            return level_sub_8004270C(a[0], a[1], a[2]);
        case 0x800869E0u: return level_sub_800869E0(va_arg(arguments, uint32));
        case 0x80086A94u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            level_sub_80086A94(a[0], a[1]); return 0u;
        case 0x8004A374u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8004A374(a[0], a[1]);
        case 0x8004A300u:
            a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
            return level_sub_8004A300(xport_guest_ref(a[0]), a[1]);
        case 0x8008A554u: sub_8008A554(); return 0u;
        case 0x8008EA70u: level_sub_8008EA70(); return 0u;
        case 0x8004DDACu: sub_8004DDAC(); return 0u;
        case 0x80061590u: sub_80061590(); return 0u;
        case 0x80061568u: sub_80061568(); return 0u;
        case 0x80049410u: level_sub_80049410(); return 0u;
        case 0x80041260u: level_sub_80041260(); return 0u;
        case 0x8005F260u: sub_8005F260(); return 0u;
        case 0x800606E0u: sub_800606E0(va_arg(arguments, uint32)); return 0u;
        case 0x8007B780u: level_sub_8007B780(); return 0u;
        case 0x8008EDDCu: level_sub_8008EDDC(va_arg(arguments, uint32)); return 0u;
        case 0x8008EC14u: sub_8008EC14(va_arg(arguments, uint32)); return 0u;
        case 0x80042790u: level_sub_80042790(); return 0u;
        case 0x8008A6A8u: level_sub_8008A6A8(); return 0u;
        case 0x80060548u: sub_80060548(); return 0u;
        case 0x800604D0u: sub_800604D0(va_arg(arguments, uint32)); return 0u;
        case 0x800501B8u: sub_800501B8(va_arg(arguments, uint32)); return 0u;
        case 0x800501CCu:
            for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
            sub_800501CC(a[0], (sint32)a[1], (sint32)a[2]); return 0u;
        case 0x800502B4u:
            for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
            sub_800502B4(a[0], a[1], a[2], a[3]); return 0u;
        default: runtime_error("Untranslated LEVEL call", address);
        }
    }
    switch (address)
    {
    case 0x800519ECu:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        sub_800519EC(a[0], a[1], a[2]); return 0u;
    case 0x80055A00u:
        sub_80055A00(); return 0u;
    case 0x80055A08u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_80055A08(a[0], a[1]); return 0u;
    case 0x80055BFCu:
        return sub_80055BFC(va_arg(arguments, uint32));
    case 0x80055CF8u:
        return (uint32)sub_80055CF8(va_arg(arguments, uint32));
    case 0x80020418u:
        sub_80020418((sint16)va_arg(arguments, uint32)); return 0u;
    case 0x80020E68u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return (uint32)__gtdf2PSX((uint64)a[0] | ((uint64)a[1] << 32),
            (uint64)a[2] | ((uint64)a[3] << 32));
    case 0x8005FC28u:
        return shell_sub_8005FC28();
    case 0x8001FC78u:
    {
        SpuReverbAttr attr = {0};
        uint32 mode = va_arg(arguments, uint32), magnitude = mode;
        sint32 result;
        if (mode & 0x8000u) magnitude = 0u - mode;
        if ((uint16)magnitude >= 10u) return (uint32)-1;
        attr.mask = 1u;
        attr.mode = (sint16)((uint16)magnitude | ((mode & 0x8000u) ? 0x100u : 0u));
        w_u32(0x800D1590u, 1u); w_u32(0x800D1594u, (uint32)attr.mode);
        if (!(uint16)magnitude) SpuSetReverb(0);
        result = SpuSetReverbModeParam(&attr);
        if (result < 0) return (uint32)result;
        w_u32(0x80030370u, (uint16)magnitude);
        w_u32(0x80030368u, r_u32(0x800358ACu + (uint16)magnitude * 4u));
        w_u32(0x80030378u, magnitude == 7u || magnitude == 8u ? 127u : 0u);
        w_u32(0x8003037Cu, magnitude == 7u ? 127u : 0u);
        return (uint16)magnitude;
    }
    case 0x8001E42Cu:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        if ((uint16)a[0] >= 24u) return (uint32)-1;
        a[1] = (uint16)((sint32)(sint16)a[1] * 129);
        a[2] = (uint16)((sint32)(sint16)a[2] * 129);
        w_u16(0x800D0D88u + (uint16)a[0] * 16u, (uint16)a[1]);
        w_u16(0x800D0D8Au + (uint16)a[0] * 16u, (uint16)a[2]);
        w_u8(0x800D0F0Cu + (uint16)a[0], r_u8(0x800D0F0Cu + (uint16)a[0]) | 3u);
        SpuSetVoiceVolume((sint16)a[0], (sint16)a[1], (sint16)a[2]); return 0u;
    case 0x8001E52Cu:
        a[0] = (uint8)va_arg(arguments, uint32);
        if (a[0] > 1u) return 1u;
        spu_native_set_mute((sint32)a[0]);
        return a[0];
    case 0x80043DF0u:
        shell_sub_80043DF0(va_arg(arguments, uint32)); return 0u;
    case 0x8004D838u:
        return shell_sub_8004D838(va_arg(arguments, uint32));
    case 0x80043518u:
        return shell_sub_80043518();
    case 0x8001B3D8u:
        a[0] = va_arg(arguments, uint32);
        return (uint32)PadGetState((sint32)(a[0] == 1u ? 16u : a[0]));
    case 0x8001B728u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        PadSetMainMode((sint32)a[0], (sint32)a[1], (sint32)a[2]);
        return 1u;
    case 0x8001B2D8u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)PadInfoMode((sint32)a[0], (sint32)a[1], (sint32)a[2]);
    case 0x800419E8u:
        shell_sub_800419E8(va_arg(arguments, uint32)); return 0u;
    case 0x80056CB4u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        shell_sub_80056CB4(a[0], a[1]); return 0u;
    case 0x8004D9D8u:
        return shell_sub_8004D9D8();
    case 0x8005D590u:
        shell_sub_8005D590(); return 0u;
    case 0x8005F3A4u:
        shell_sub_8005F3A4(va_arg(arguments, uint32)); return 0u;
    case 0x8003D8ECu:
        return (uint32)shell_sub_8003D8EC(va_arg(arguments, uint32));
    case 0x8003D890u:
        return (uint32)shell_sub_8003D890(va_arg(arguments, uint32));
    case 0x80060C7Cu:
        shell_sub_80060C7C(); return 0u;
    case 0x80061F00u:
        shell_sub_80061F00(); return 0u;
    case 0x8003D03Cu:
        return shell_sub_8003D03C();
    case 0x8004A8BCu:
        shell_sub_8004A8BC(); return 0u;
    case 0x8006CDF8u:
        return shell_sub_8006CDF8();
    case 0x8006C600u:
        return shell_sub_8006C600();
    case 0x8006A888u:
        return shell_sub_8006A888();
    case 0x80072D38u:
        return shell_sub_80072D38();
    case 0x8006D760u:
        return shell_sub_8006D760();
    case 0x80072038u:
        return shell_sub_80072038();
    case 0x80070960u:
        return shell_sub_80070960();
    case 0x80069C68u:
        return shell_sub_80069C68();
    case 0x80063E30u:
        return shell_sub_80063E30();
    case 0x800640A0:
        progress_enter_screen(va_arg(arguments, uint32), 0); return 0;
    case 0x8006D9D0:
        progress_enter_screen(va_arg(arguments, uint32), 1); return 0;
    case 0x80074D20u:
        return shell_sub_80074D20();
    case 0x80067820u:
        return shell_sub_80067820();
    case 0x800687A0u:
        return shell_sub_800687A0();
    case 0x80066830u:
        return shell_sub_80066830();
    case 0x8003D9D8u:
        return shell_sub_8003D9D8();
    case 0x8004FB30u:
        return shell_sub_8004FB30();
    case 0x8003FD60u:
        return shell_sub_8003FD60();
    case 0x800429A0u:
        native_render_movie_screen(va_arg(arguments, uint32)); return 0u;
    case 0x80042C58u:
        return shell_sub_80042C58();
    case 0x8003ECE0u:
        return shell_sub_8003ECE0();
    case 0x80046690u:
        return shell_sub_80046690();
    case 0x8005A720u:
        return shell_sub_8005A720();
    case 0x80056230u:
        return shell_sub_80056230();
    case 0x8005C120u:
        return shell_sub_8005C120();
    case 0x80057B50u:
        return shell_sub_80057B50();
    case 0x8006FA48u:
        return shell_sub_8006FA48();
    case 0x8004E3E0u:
        return shell_sub_8004E3E0();
    case 0x80063510u:
        for (i = 0u; i < 7u; ++i) a[i] = va_arg(arguments, uint32);
        shell_sub_80063510(a[0], (sint32)a[1], a[2], a[3], a[4], a[5], a[6]); return 0u;
    case 0x8003BE58u:
        return shell_sub_8003BE58();
    case 0x8003BEE8u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return shell_sub_8003BEE8(a[0], (sint32)a[1]);
    case 0x8003C4ACu:
        return shell_sub_8003C4AC(va_arg(arguments, uint32));
    case 0x80063A3Cu:
        shell_sub_80063A3C(va_arg(arguments, uint32));
        return 0u;
    case 0x80063AA8u:
        shell_sub_80063AA8(va_arg(arguments, uint32));
        return 0u;
    case 0x8004DE8Cu:
        return shell_sub_8004DE8C(va_arg(arguments, uint32));
    case 0x8004D794u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
        shell_sub_8004D794(a[0], a[1], a[2]); return 0u;
    case 0x80053418u:
        return shell_sub_80053418(va_arg(arguments, uint32));
    case 0x8004DE14u:
        shell_sub_8004DE14(); return 0u;
    case 0x80058F8Cu:
        shell_sub_80058F8C(va_arg(arguments, uint32)); return 0u;
    case 0x8004E16Cu:
        shell_sub_8004E16C(va_arg(arguments, uint32)); return 0u;
    case 0x80060D1Cu:
        shell_sub_80060D1C(); return 0u;
    case 0x80063070u:
        return shell_sub_80063070(va_arg(arguments, uint32));
    case 0x800630CCu:
        shell_sub_800630CC(); return 0u;
    case 0x80063124u:
        shell_sub_80063124(); return 0u;
    case 0x8005F5E4u:
        return shell_sub_8005F5E4(va_arg(arguments, uint32));
    case 0x800492D0u:
        return shell_sub_800492D0();
    case 0x8001AB5Cu:
        return sub_8001AB5C(va_arg(arguments, uint32));
    case 0x8001AB2Cu:
        return sub_8001AB2C(va_arg(arguments, uint32));
    case 0x80019640u:
        return sub_80019640(va_arg(arguments, uint32));
    case 0x8001D140u:
        return sub_8001D140(va_arg(arguments, uint32));
    case 0x8001C9A8u:
        return (uint32)rsin((sint32)va_arg(arguments, uint32));
    case 0x8001BC68u: return sub_8001BC68(va_arg(arguments, uint32));
    case 0x80016A40u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return VectorNormalSS((SVECTOR *)draft_guest_pointer(a[0], 6u),
            (SVECTOR *)draft_guest_pointer(a[1], 6u));
    case 0x8001676Cu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        RotMatrix((SVECTOR *)draft_guest_pointer(a[0], 6u),
            (MATRIX *)draft_guest_pointer(a[1], 18u)); return a[1];
    case 0x8001DAE0u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        for (i = 0u; i < 5u; ++i) xport_gte_write_control(i, r_u32(a[0] + i * 4u));
        xport_gte_write_data(0u, r_u32(a[1])); xport_gte_write_data(1u, r_u32(a[1] + 4u));
        xport_gte_execute(0x486012u);
        a[3] = xport_gte_read_data(9u); a[4] = xport_gte_read_data(10u); a[5] = xport_gte_read_data(11u);
        w_u16(a[2], a[3]); w_u16(a[2] + 2u, a[4]); w_u16(a[2] + 4u, a[5]); return a[2];
    case 0x8001BC28u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        TransposeMatrix((MATRIX *)draft_guest_pointer(a[0], 18u),
            (MATRIX *)draft_guest_pointer(a[1], 18u)); return a[1];
    case 0x80013AE4u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        sub_80013AE4(a[0], (const MATRIX *)psx_addr(a[1], sizeof(MATRIX)), a[2], a[3]); return 0u;
    case 0x80013E58u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_80013E58(a[0], (sint16 *)psx_addr(a[1], 18u)); return a[1];
    case 0x80013F98u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_80013F98(a[0], a[1], a[2]);
    case 0x8001536Cu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return (uint32)ratan2((sint32)a[0], (sint32)a[1]);
    case 0x80016188u:
        return SquareRoot0((sint32)va_arg(arguments, uint32));
    case 0x80016168u:
        sub_80016168(va_arg(arguments, uint32));
        return 0u;
    case 0x8001C908u:
        return (uint32)rcos((sint32)va_arg(arguments, uint32));
    case 0x8001CB6Cu:
        sub_8001CB6C(); return 0u;
    case 0x80016D40u:
        return sub_80016D40(va_arg(arguments, uint32));
    case 0x800158ACu:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        if (!a[0] || (sint32)a[2] <= 0) return 0u;
        memset(draft_guest_pointer(a[0], a[2]), (uint8)a[1], a[2]);
        return a[0];
    case 0x8003BE8Cu:
        return shell_sub_8003BE8C(va_arg(arguments, uint32));
    case 0x8003C028u:
        return shell_sub_8003C028(va_arg(arguments, uint32));
    case 0x80058FB0u:
        shell_sub_80058FB0(va_arg(arguments, uint32)); return 0u;
    case 0x8003F038u:
        shell_sub_8003F038(va_arg(arguments, uint32)); return 0u;
    case 0x800496A0u:
        return shell_sub_800496A0(va_arg(arguments, uint32));
    case 0x800498E8u:
        return shell_sub_800498E8(va_arg(arguments, uint32));
    case 0x80049A6Cu:
        return shell_sub_80049A6C(va_arg(arguments, uint32));
    case 0x80049B54u:
        return shell_sub_80049B54(va_arg(arguments, uint32));
    case 0x80049DA8u:
        return shell_sub_80049DA8(va_arg(arguments, uint32));
    case 0x80049C60u:
        return shell_sub_80049C60(va_arg(arguments, uint32));
    case 0x800204C8u:
        sub_800204C8(); return 0u;
    case 0x8001D120u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_8001D120((sint32)a[0], a[1]); return 0u;
    case 0x8001D160u:
        sub_8001D160(); return 0u;
    case 0x800269C8u:
        sub_800269C8(); return 0u;
    case 0x8001CFB4u:
        return sub_8001CFB4();
    case 0x80016D30u:
        return sub_80016D30();
    case 0x80022E54u:
        return sub_80022E54();
    case 0x8002666Cu:
        return sub_8002666C(va_arg(arguments, uint32));
    case 0x8001DFB0u:
        sub_8001DFB0(va_arg(arguments, uint32)); return 0u;
    case 0x8001C6D8u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_8001C6D8((sint32)a[0], (sint32)a[1]); return 0u;
    case 0x8001C714u:
        sub_8001C714(va_arg(arguments, uint32)); return 0u;
    case 0x8002669Cu:
        sub_8002669C(va_arg(arguments, uint32)); return 0u;
    case 0x800266ACu:
        sub_800266AC(va_arg(arguments, uint32)); return 0u;
    case 0x80016A70u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_80016A70(a[0], a[1], a[2], a[3]);
    case 0x8001716Cu:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_8001716C(a[0], a[1], a[2]);
    case 0x80049324u:
        return shell_sub_80049324(va_arg(arguments, uint32));
    case 0x8005FB50u:
        shell_sub_8005FB50(va_arg(arguments, uint32)); return 0u;
    case 0x80045234u:
        return shell_sub_80045234();
    case 0x8004CDECu:
        shell_sub_8004CDEC(va_arg(arguments, uint32)); return 0u;
    case 0x80053358u:
        return shell_sub_80053358(va_arg(arguments, uint32));
    case 0x8003EF24u:
        shell_sub_8003EF24(va_arg(arguments, uint32)); return 0u;
    case 0x8003F068u:
        shell_sub_8003F068(va_arg(arguments, uint32)); return 0u;
    case 0x8003F014u:
        shell_sub_8003F014(va_arg(arguments, uint32)); return 0u;
    case 0x8003FA7Cu:
        shell_sub_8003FA7C(va_arg(arguments, uint32)); return 0u;
    case 0x8003FAA0u:
        return shell_sub_8003FAA0(va_arg(arguments, uint32));
    case 0x8003F6ECu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        shell_sub_8003F6EC(a[0], a[1]); return 0u;
    case 0x80062108u:
        shell_sub_80062108(va_arg(arguments, uint32)); return 0u;
    case 0x8003CA30u:
        return shell_sub_8003CA30(va_arg(arguments, uint32));
    case 0x8003E9B8:
        return sub_8003E9B8(va_arg(arguments, uint32));
    case 0x8004315C:
        return sub_8004315C(va_arg(arguments, uint32));
    case 0x800448E0:
        return sub_800448E0(va_arg(arguments, uint32));
    case 0x80048A34:
        return sub_80048A34(va_arg(arguments, uint32));
    case 0x80056A28:
        return sub_80056A28(va_arg(arguments, uint32));
    case 0x80058444:
        return sub_80058444(va_arg(arguments, uint32));
    case 0x8005BE94:
        return sub_8005BE94(va_arg(arguments, uint32));
    case 0x8005CDCC:
        return sub_8005CDCC(va_arg(arguments, uint32));
    case 0x8005A430u:
        return sub_8005A430(va_arg(arguments, uint32));
    case 0x8005F258u:
        return shell_sub_8005F258(va_arg(arguments, uint32));
    case 0x80059030u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        shell_sub_80059030(a[0], a[1]); return 0u;
    case 0x80053C8Cu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return shell_sub_80053C8C(a[0], a[1]);
    case 0x800172D8u:
        return native_draw_otag(va_arg(arguments, uint32));
    case 0x8003CCECu:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        shell_sub_8003CCEC(a[0], a[1], a[2]); return 0u;
    case 0x8004BF74u:
        return shell_sub_8004BF74(va_arg(arguments, uint32));
    case 0x8004CAF4u:
        shell_sub_8004CAF4(va_arg(arguments, uint32)); return 0u;
    case 0x8004C7A0u:
    case 0x8004C860u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        if (address == 0x8004C7A0u) shell_sub_8004C7A0(a[0], a[1]);
        else sub_8004C860(a[0], a[1]);
        return 0u;
    case 0x8004C948u:
        sub_8004C948(va_arg(arguments, uint32)); return 0u;
    case 0x8004CA40u:
        shell_sub_8004CA40(va_arg(arguments, uint32)); return 0u;
    case 0x8004CBC0u:
        sub_8004CBC0(va_arg(arguments, uint32)); return 0u;
    case 0x8004CCACu:
        shell_sub_8004CCAC(va_arg(arguments, uint32)); return 0u;
    case 0x8004CD58u:
        sub_8004CD58(va_arg(arguments, uint32)); return 0u;
    case 0x8004CE68u:
        sub_8004CE68(va_arg(arguments, uint32)); return 0u;
    case 0x8004CEC8u:
        sub_8004CEC8(va_arg(arguments, uint32)); return 0u;
    case 0x8004CF44u:
        sub_8004CF44(va_arg(arguments, uint32)); return 0u;
    case 0x8004C51Cu:
    case 0x8004C710u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        if (address == 0x8004C51Cu) return shell_sub_8004C51C(a[0], a[1]);
        shell_sub_8004C710(a[0], a[1]); return 0u;
    case 0x8004D508u:
        shell_sub_8004D508(va_arg(arguments, uint32)); return 0u;
    case 0x8004CFB4u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        shell_sub_8004CFB4(a[0], a[1]); return 0u;
    case 0x8004D694u:
        shell_sub_8004D694(va_arg(arguments, uint32)); return 0u;
    case 0x8004BDB4u:
        return shell_sub_8004BDB4(va_arg(arguments, uint32));
    case 0x8004BEECu:
        return shell_sub_8004BEEC(va_arg(arguments, uint32));
    case 0x8005A1ECu:
        shell_sub_8005A1EC(va_arg(arguments, uint32)); return 0u;
    case 0x8004E1B8u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        shell_sub_8004E1B8(a[0], a[1]); return 0u;
    case 0x8004DD9Cu:
        shell_sub_8004DD9C(); return 0u;
    case 0x8001D590u:
        return psx_float_bits(__floatsisf(va_arg(arguments, uint32)));
    case 0x8001D450u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return __mulsf3PSX(a[0], a[1]);
    case 0x8001D3F0u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_8001D3F0(a[0], a[1]);
    case 0x8001D930u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return psx_float_bits(psx_float_value(a[0]) + psx_float_value(a[1]));
    case 0x8001D1F0u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return psx_float_bits(__divsf3(psx_float_value(a[0]), psx_float_value(a[1])));
    case 0x8001E11Cu:
        return __fixsfsi(psx_float_value(va_arg(arguments, uint32)));
    case 0x8003C110u:
        return shell_sub_8003C110(va_arg(arguments, uint32));
    case 0x8003C30Cu:
    case 0x8003C448u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        if (address == 0x8003C30Cu) shell_sub_8003C30C(a[0], a[1], (sint32)a[2], a[3]);
        else shell_sub_8003C448(a[0], a[1], (sint32)a[2], a[3]);
        return 0u;
    case 0x80053150u:
        return shell_sub_80053150(va_arg(arguments, uint32));
    case 0x80052FE8u:
        return shell_sub_80052FE8(va_arg(arguments, uint32));
    case 0x80051EF4u:
        for (i = 0u; i < 6u; ++i) a[i] = va_arg(arguments, uint32);
        return shell_sub_80051EF4(a[0], a[1], a[2], a[3], a[4], a[5]);
    case 0x80051EC0u:
        for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
        return draft_missing_call(0x80051EF4u, a[0], a[1], (uint32)(sint32)(sint16)a[2], a[3], a[4], 1u);
    case 0x8004B2DCu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
        return shell_sub_8004B2DC(a[0], a[1], a[2]);
    case 0x8004AAA4u:
    case 0x8004AC98u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
        if (address == 0x8004AC98u) return shell_sub_8004AC98(a[0], a[1], a[2]);
        shell_sub_8004AAA4(a[0], a[1], a[2]); return 0u;
    case 0x8004B10Cu:
    case 0x8004B974u:
    case 0x8004C21Cu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
        if (address == 0x8004B10Cu) return shell_sub_8004B10C(a[0], a[1], a[2]);
        if (address == 0x8004B974u) return shell_sub_8004B974(a[0], a[1], a[2]);
        return shell_sub_8004C21C(a[0], a[1], a[2]);
    case 0x80058CC8u:
        shell_sub_80058CC8(va_arg(arguments, uint32)); return 0u;
    case 0x80058FE0u:
        shell_sub_80058FE0(va_arg(arguments, uint32)); return 0u;
    case 0x8004E0BCu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        shell_sub_8004E0BC(a[0], a[1]); return 0u;
    case 0x80058928u:
        return shell_sub_80058928();
    case 0x8006349Cu:
        return shell_sub_8006349C();
    case 0x80049E90u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return shell_sub_80049E90(a[0], a[1]);
    case 0x80041790u:
        return shell_sub_80041790();
    case 0x8004DC40u:
        shell_sub_8004DC40(); return 0u;
    case 0x80020218u:
        return (uint32)spu_native_vab_address((sint16)va_arg(arguments, uint32));
    case 0x80062F50u:
        return sub_80062F50(va_arg(arguments, uint32));
    case 0x80062F70u:
        return shell_sub_80062F70(va_arg(arguments, uint32));
    case 0x80045328u:
        shell_sub_80045328(va_arg(arguments, uint32)); return 0u;
    case 0x8001552Cu:
        return sub_8001552C();
    case 0x8001555Cu:
        a[0] = va_arg(arguments, uint32);
        sub_8001555C(a[0]); return 0u;
    case 0x80020968u:
    {
        SpuCommonAttr attr = {0};
        SpuExtAttr *serial;
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        if ((uint8)a[0] > 1u || (uint8)a[1] > 1u)
            runtime_error("Invalid serial audio switch", address);
        serial = (uint8)a[0] ? &attr.ext : &attr.cd;
        attr.mask = ((uint8)a[1] ? 0x100u : 0x200u) << ((uint8)a[0] ? 4u : 0u);
        if ((uint8)a[1]) serial->mix = (sint8)a[2];
        else serial->reverb = (sint8)a[2];
        SpuSetCommonAttr(&attr);
        return 0u;
    }
    case 0x8001E2ECu:
    {
        SpuCommonAttr attr = {0};
        SpuExtAttr *serial;
        sint32 left, right;
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        if ((uint8)a[0] > 1u) runtime_error("Invalid serial audio volume", a[0]);
        serial = (uint8)a[0] ? &attr.ext : &attr.cd;
        attr.mask = (uint8)a[0] ? 0xC00u : 0xC0u;
        left = (sint16)a[1]; right = (sint16)a[2];
        if (left >= 128) left = 127;
        if (right >= 128) right = 127;
        serial->volume.left = (sint16)(left * 258);
        serial->volume.right = (sint16)(right * 258);
        SpuSetCommonAttr(&attr);
        return 0u;
    }
    case 0x80063834u:
        shell_sub_80063834(va_arg(arguments, uint32)); return 0u;
    case 0x800637FCu:
        shell_sub_800637FC(); return 0u;
    case 0x8001E4BCu:
        return sub_8001E4BC();
    case 0x8001E4CCu:
        sub_8001E4CC(); return 0u;
    case 0x8001F70Cu:
    {
        SpuReverbAttr attr = {0};
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        attr.mask = 6u;
        attr.depth.left = (sint16)(((sint32)(sint16)a[0] * 32767) / 127);
        attr.depth.right = (sint16)(((sint32)(sint16)a[1] * 32767) / 127);
        w_u32(0x800D1590u, 6u);
        w_u16(0x800D1598u, (uint16)attr.depth.left); w_u16(0x800D159Au, (uint16)attr.depth.right);
        SpuSetReverbDepth(&attr);
        return 0u;
    }
    case 0x8001FDB8u:
        a[0] = va_arg(arguments, uint32);
        sub_8001FDB8((sint32)a[0]);
        return 0u;
    case 0x8001E4DCu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        SsSetMVol((sint16)a[0], (sint16)a[1]); return 0u;
    case 0x80020138u:
        sub_80020138(); return 0u;
    case 0x800201F8u:
        sub_800201F8(); return 0u;
    case 0x8001FC58u:
        sub_8001FC58(); return 0u;
    case 0x800203C8u:
        sub_800203C8(va_arg(arguments, uint32)); return 0u;
    case 0x80021B80u:
        a[0] = va_arg(arguments, uint32);
        sub_80021B80((sint32)a[0]);
        return 0u;
    case 0x8001AF68u:
        sub_8001AF68(); return 0u;
    case 0x80015B68u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_80015B68(a[0], a[1]); return 0u;
    case 0x8001586Cu:
        sub_8001586C(va_arg(arguments, uint32)); return 0u;
    case 0x80015BE8u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_80015BE8(a[0], a[1]); return 0u;
    case 0x800195D0u:
        return (uint32)native_cd_read_status(va_arg(arguments, uint32));
    case 0x8001DD80u:
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001DD80((sint32)a[0]);
    case 0x8001C698u:
        a[0] = va_arg(arguments, uint32);
        return sub_8001C698(a[0]);
    case 0x8001DF40u:
        a[0] = va_arg(arguments, uint32);
        return sub_8001DF40(a[0]);
    case 0x80015C08u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        SpuSetVoiceVolume((sint32)a[0], (sint16)(a[1] & 0x7FFFu), (sint16)(a[2] & 0x7FFFu));
        return 0u;
    case 0x800157BCu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        SpuSetVoicePitch((sint32)a[0], (uint16)a[1]); return 0u;
    case 0x80015D38u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        a[1] = sub_8002178C(0xFFFFFFFFu, a[1]);
        SpuSetVoiceStartAddr((sint32)a[0], a[1] << 3); return 0u;
    case 0x8001559Cu:
    {
        SpuVoiceAttr attr = {0};
        uint32 sustain = 0x4000u;
        for (i = 0u; i < 9u; ++i) a[i] = va_arg(arguments, uint32);
        if (a[0] >= 24u) runtime_error("Invalid native ADSR voice", a[0]);
        attr.voice = 1u << a[0];
        attr.mask = SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
        attr.adsr1 = (uint16)(((a[1] & 127u) << 8) | ((a[2] & 15u) << 4) | (a[5] & 15u) | ((a[6] == 5u) << 15));
        if (a[7] == 1u) sustain = 0u;
        else if (a[7] == 5u) sustain = 0x8000u;
        else if (a[7] == 7u) sustain = 0xC000u;
        if (a[8] == 7u) sustain |= 32u;
        attr.adsr2 = (uint16)(((a[3] & 127u) << 6) | (a[4] & 31u) | sustain);
        SpuSetVoiceAttr(&attr); return 0u;
    }
    case 0x8001573Cu:
        a[0] = va_arg(arguments, uint32);
        return (sint32)a[0] < 0 ? 0u - a[0] : a[0];
    case 0x8001DB60u:
        return sub_8001DB60(va_arg(arguments, uint32));
    case 0x8001DB40u:
        sub_8001DB40(va_arg(arguments, uint32)); return 0u;
    case 0x8001DD50u:
        return (uint32)sub_8001DD50((sint32)va_arg(arguments, uint32));
    case 0x8001DF70u:
        return sub_8001DF70(va_arg(arguments, uint32));
    case 0x8001AF98u: {
        uint32 rotation = va_arg(arguments, uint32), matrix = va_arg(arguments, uint32);
        return sub_8001AF98(rotation, matrix);
    }
    case 0x800165D8u: {
        uint32 matrix = va_arg(arguments, uint32), scale = va_arg(arguments, uint32);
        return sub_800165D8(matrix, scale);
    }
    case 0x800158DCu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32) & 0xFFFFFFu;
        if (a[0] <= 1u) {
            /* Native SPU owns key events; retain the SDK key bitmap */
            SpuSetKey((sint32)a[0], a[1]);
            a[2] = r_u32(0x80030358u);
            w_u32(0x80030358u, a[0] ? a[2] | a[1] : a[2] & ~a[1]);
        }
        return 0u;
    case 0x800156DCu:
        return SpuSetTransferStartAddr(va_arg(arguments, uint32));
    case 0x8001556Cu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_8001556C(a[0], a[1]);
    case 0x80016718u: return sub_80016718(va_arg(arguments, uint32));
    case 0x80016248u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_80016248((sint32)a[0], a[1]);
    case 0x80016A10u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); return sub_80016A10(a[0], a[1]);
    case 0x80016578u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32); return sub_80016578(a[0], a[1], a[2]);
    case 0x800163E8u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32); return sub_800163E8(a[0], a[1], a[2]);
    case 0x80016218u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_80016218(a[0], a[1]);
    case 0x80016B30u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32); a[2] = va_arg(arguments, uint32);
        return sub_80016B30(a[0], a[1], a[2]);
    case 0x80015C88u:
        return (uint32)SpuIsTransferCompleted((sint32)va_arg(arguments, uint32));
    case 0x80020268u:
    {
        static const uint8 silence[1024] = {0};
        uint32 remaining = va_arg(arguments, uint32), written = 0u;
        uint32 destination = (uint32)r_u16(0x800302D4u) << (r_u32(0x800302E4u) & 31u);
        do
        {
            uint32 bytes = remaining > 1024u ? 1024u : (remaining + 63u) & ~63u;
            uint32 first = bytes;
            if (first > 0x80000u - (destination & 0x7FFFFu)) first = 0x80000u - (destination & 0x7FFFFu);
            if (!spu_upload(destination & 0x7FFFFu, silence, first) ||
                (first < bytes && !spu_upload(0u, silence + first, bytes - first)))
                runtime_error("Native SPU memory clear failed", destination);
            written += bytes;
            if (remaining <= 1024u) break;
            remaining -= 1024u; destination += 1024u;
        } while (1);
        w_u32(0x800302F0u, 1u);
        return written;
    }
    case 0x800631D0u:
        shell_sub_800631D0(); return 0u;
    case 0x8003D3A0u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return shell_sub_8003D3A0(a[0], a[1], a[2]);
    case 0x8003D3E8u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return shell_sub_8003D3E8(a[0], a[1], a[2]);
    case 0x8003D500u:
        return shell_sub_8003D500(va_arg(arguments, uint32));
    case 0x8003D594u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return (uint32)shell_sub_8003D594(a[0], a[1], a[2]);
    case 0x800767E0u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        shell_sub_800767E0(a[0], a[1]); return 0u;
    case 0x8005F580u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return shell_sub_8005F580(a[0], a[1], a[2]);
    case 0x8005F614u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return shell_resource_find(a[0], a[1], (uint32 *)draft_guest_pointer(a[2], 4u));
    case 0x8001E2ACu:
        return (uint32)(sint32)sub_8001E2AC(va_arg(arguments, uint32));
    case 0x8001E64Cu:
        return (uint32)(sint32)sub_8001E64C(va_arg(arguments, uint32));
    case 0x8001E5ECu:
        sub_8001E5EC(va_arg(arguments, uint32)); return 0u;
    case 0x80020A28u:
        sub_80020A28(va_arg(arguments, uint32)); return 0u;
    case 0x80020A58u:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        sub_80020A58((sint32)a[0], (sint32)a[1], (sint32)a[2]); return 0u;
    case 0x80020A78u:
        sub_80020A78(va_arg(arguments, uint32)); return 0u;
    case 0x80020BB8u:
        sub_80020BB8(va_arg(arguments, uint32)); return 0u;
    case 0x8001E61Cu:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return (uint32)sub_8001E61C(a[0], a[1], a[2], a[3]);
    case 0x8001E1CCu:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_8001E1CC(a[0], (sint32)a[1], (sint32)a[2]);
    case 0x8001E23Cu:
        for (i = 0u; i < 3u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_8001E23C(a[0], (sint32)a[1], (sint32)a[2]);
    case 0x8001E3FCu:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_8001E3FC(a[0], (sint32)a[1]);
    case 0x8006118Cu:
        shell_sub_8006118C(va_arg(arguments, uint32)); return 0u;
    case 0x800619C0u:
        shell_sub_800619C0(va_arg(arguments, uint32)); return 0u;
    case 0x8005F89Cu:
        for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
        return shell_sub_8005F89C(a[0], a[1], a[2], a[3], a[4]);
    case 0x8005F7A0u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return shell_sub_8005F7A0(a[0], a[1]);
    case 0x800451F0u:
        return shell_sub_800451F0(va_arg(arguments, uint32));
    case 0x80045260u:
        return shell_sub_80045260(va_arg(arguments, uint32));
    case 0x8003CFD8u:
        return shell_sub_8003CFD8(va_arg(arguments, uint32));
    case 0x80019E20u:
        return sdk_80019E20_native();
    case 0x80019F64u:
        return native_cd_reset();
    case 0x8001BE18u:
    {
        uint32 output = va_arg(arguments, uint32);
        uint32 format = va_arg(arguments, uint32);
        sprintf_require_native_variadic_profile(output, format);
        return psx_format_arguments(xport_guest_ref(output), xport_guest_ref(format),
            xport_guest_ref(0x8002E168u), sprintf_variadic_argument_native, &arguments);
    }
    case 0x8001B228u:
    {
        uint32 first = va_arg(arguments, uint32);
        uint32 second = va_arg(arguments, uint32);
        sub_80025A6C();
        if (!PadInitDirectPSX(first, second))
            runtime_error("Native PAD initialization failed", first);
        return 1u;
    }
    case 0x8001B4A8u:
        if (!PadStartComPSX()) runtime_error("Native PAD start failed", address);
        return 1u;
    case 0x8001B574u:
        PadStopCom();
        return 0u;
    case 0x80026708u:
    {
        uint32 index;
        /* Native transfer completion delivers callbacks directly */
        dma_pending = 0u;
        for (index = 0u; index < 8u; ++index) w_u32(0x80035000u + 4u * index, 0u);
        return 0x800268D4u;
    }
    case 0x800268D4u:
    {
        uint32 channel = va_arg(arguments, uint32);
        uint32 callback = va_arg(arguments, uint32);
        uint32 previous;
        if (channel >= 7u) runtime_error("Invalid DMA callback slot", channel);
        previous = r_u32(0x80035000u + channel * 4u);
        w_u32(0x80035000u + channel * 4u, callback);
        return previous;
    }
    case 0x80026754u:
    {
        uint32 channel, pending, callback;
        while ((pending = dma_pending) != 0u)
        {
            for (channel = 0u; channel < 7u; ++channel)
            {
                if (!(pending & (1u << channel))) continue;
                dma_pending &= ~(1u << channel);
                callback = r_u32(0x80035000u + channel * 4u);
                if (callback) draft_indirect_call(callback);
            }
        }
        return 0u;
    }
    case 0x8001D1D8u:
        /* Native CD services have no BIOS CD interrupt handler to remove */
        return 0u;
    case 0x80022390u:
    {
        (void)sub_80022390();
        return 0x80022454u;
    }
    case 0x800223E8u:
    {
        trapIntrVSync();
        return 0u;
    }
    case 0x80022454u:
    {
        uint32 index = va_arg(arguments, uint32);
        uint32 callback = va_arg(arguments, uint32);
        return vsync_callback_image_guest(index, callback, NULL);
    }
    case 0x80022510u:
        return ChangeClearPAD(va_arg(arguments, uint32));
    case 0x80022520u:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return ChangeClearRCnt(a[0], a[1]);
    case 0x80015DB8u:
        return (uint32)VSync((sint32)va_arg(arguments, uint32));
    case 0x800266F8u:
        native_irq_install(va_arg(arguments, uint32));
        return 0u;
    case 0x8001E07Cu:
        sub_8001E07C(); return 0u;
    case 0x80015B28u:
    {
        uint32 format_address = va_arg(arguments, uint32);
        return sdk_prnt_guest_native(1, format_address, arguments);
    }
    case 0x8001ABC8u:
    {
        uint32 destination = va_arg(arguments, uint32), source = va_arg(arguments, uint32);
        return strcat_guest(destination, source);
    }
    case 0x8001AD48u:
    {
        uint32 destination = va_arg(arguments, uint32);
        uint32 source = va_arg(arguments, uint32);
        return strcpy_guest(destination, source);
    }
    case 0x800154ECu:
    {
        uint32 destination = va_arg(arguments, uint32);
        uint32 source = va_arg(arguments, uint32);
        uint32 bytes = va_arg(arguments, uint32);
        uint32 output = destination;
        if (!destination) return 0u;
        while ((sint32)bytes > 0) {
            uint32 byte = r_u8(source);
            ++source;
            --bytes;
            w_u8(output++, byte);
        }
        return destination;
    }
    case 0x8001575Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_8001575C(a[0], a[1]);
    }
    case 0x80015A9Cu:
        a[0] = va_arg(arguments, uint32);
        for (i = 0u; i < 24u; ++i) w_u8(a[0] + i, (uint8)SpuGetKeyStatus(1u << i));
        return 0u;
    case 0x8001582Cu:
    {
        sub_8001582C();
        return 0;
    }
    case 0x80016B60u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)native_reset_graph(a[0]);
    }
    case 0x80016CD4u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80016CD4(a[0]);
    }
    case 0x80016DA0u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80016DA0(a[0]); return 0;
    }
    case 0x80016E38u:
    {
        a[0] = va_arg(arguments, uint32);
        return native_draw_sync(a[0]);
    }
    case 0x80016EA0u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80016EA0(a[0], a[1]);
    }
    case 0x80016FBCu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_80016FBC(a[0], a[1], a[2], a[3]);
    }
    case 0x8001704Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001704C(a[0], a[1]);
    }
    case 0x800170ACu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_800170AC(a[0], a[1], a[2]);
    }
    case 0x8001722Cu:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        ClearOTagR((uint32 *)draft_guest_pointer(a[0], a[1] * 4u), (sint32)a[1]);
        w_u32(0x8002DFD8u, 0x04000000u | (0x8002DFC4u & 0xFFFFFFu));
        w_u32(a[0], 0x8002DFD8u & 0xFFFFFFu);
        return a[0];
    case 0x8001BA68u:
        sub_8001BA68((sint32)va_arg(arguments, uint32)); return 0u;
    case 0x8001BA78u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_8001BA78((sint32)a[0], (sint32)a[1]); return 0u;
    case 0x80010B60u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_80010B60(a[0], a[1], a[2], a[3]);
    case 0x80010000u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_80010000(a[0], a[1], a[2], a[3]);
    case 0x80010A7Cu:
        for (i = 0; i < 5; ++i) a[i] = va_arg(arguments, uint32);
        return sub_80010A7C(a[0], a[1], a[2], a[3], a[4], 0x1F800000);
    case 0x80011214u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_80011214(a[0], a[1]);
    case 0x80011AB0u: return sub_80011AB0(va_arg(arguments, uint32));
    case 0x800114B0u: {
        uint32 colors[3];
        for (i = 0; i < 3; ++i) a[i] = va_arg(arguments, uint32);
        for (i = 0; i < 3; ++i) colors[i] = r_u32(a[2] + i * 4);
        sub_800114B0(a[0], a[1], 0x1F800000, colors);
        for (i = 0; i < 3; ++i) w_u32(a[2] + i * 4, colors[i]);
        return 0;
    }
    case 0x8001BA18u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_8001BA18((sint32)a[0], (sint32)a[1]);
    case 0x8001B9A8u:
        sub_8001B9A8(va_arg(arguments, uint32)); return 0u;
    case 0x8001B9C8u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        sub_8001B9C8(a[0], (sint32)a[1], (sint32)a[2], a[3]); return 0u;
    case 0x8001B9F8u:
        sub_8001B9F8(va_arg(arguments, uint32)); return 0u;
    case 0x8001BA38u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_8001BA38(a[0], a[1]); return 0u;
    case 0x8001C768u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        RotMatrixZ((sint32)a[0], (MATRIX *)draft_guest_pointer(a[1], 32u));
        return a[1];
    case 0x8001BD08u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        MulMatrix0((MATRIX *)draft_guest_pointer(a[0], 20u),
            (MATRIX *)draft_guest_pointer(a[1], 20u),
            (MATRIX *)draft_guest_pointer(a[1], 20u));
        return a[1];
    case 0x8001B968u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return GetTPage((sint32)a[0], (sint32)a[1], (sint32)a[2], (sint32)a[3]);
    case 0x8001BB28u:
        for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_8001BB28(a[0], (sint32)a[1], (sint32)a[2], (sint32)a[3], (sint32)a[4]);
    case 0x8001C748u:
        sub_8001C748(va_arg(arguments, uint32)); return 0u;
    case 0x8001B8C8u:
        for (i = 0u; i < 5u; ++i) a[i] = va_arg(arguments, uint32);
        SetDrawMode(draft_guest_pointer(a[0], 12u), a[1], a[2], a[3],
            a[4] ? (PSX_RECT *)draft_guest_pointer(a[4], 8u) : NULL);
        return 0u;
    case 0x80017234u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_80017234(a[0], a[1], a[2]);
    }
    case 0x800172E0u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800172E0(a[0], a[1]);
    }
    case 0x80017348u:
    {
        a[0] = va_arg(arguments, uint32);
        return sub_80017348(a[0]);
    }
    case 0x80017408u:
    {
        a[0] = va_arg(arguments, uint32);
        return sub_80017408(a[0]);
    }
    case 0x80017AF8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80017AF8(a[0], a[1]);
    }
    case 0x80017D68u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_80017D68(a[0], a[1], a[2]);
    }
    case 0x80017D88u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80017D88(a[0], a[1]);
    }
    case 0x80017E20u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80017E20(a[0], a[1]);
    }
    case 0x80017EB8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80017EB8(a[0], a[1]);
    }
    case 0x80017ED4u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80017ED4(a[0]);
    }
    case 0x80017F6Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80017F6C(a[0], a[1]);
    }
    case 0x8001804Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001804C(a[0], a[1]);
    }
    case 0x8001827Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001827C(a[0], a[1]);
    }
    case 0x80018738u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80018738(a[0]); return 0;
    }
    case 0x80018794u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80018794(a[0]); return 0;
    }
    case 0x800187DCu:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_800187DC(a[0]);
    }
    case 0x80018830u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_80018830(a[0], a[1], (sint32)a[2], a[3]);
    }
    case 0x80018AE0u:
    {
        return (uint32)sub_80018AE0();
    }
    case 0x80018D40u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80018D40(a[0]);
    }
    case 0x80018E7Cu:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80018E7C(a[0]);
    }
    case 0x80018FB8u:
    {
        sub_80018FB8(); return 0;
    }
    case 0x80018FECu:
    {
        return (uint32)sub_80018FEC();
    }
    case 0x80019130u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80019130(a[0]);
    }
    case 0x800191F8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        sub_800191F8(a[0], a[1], a[2]); return 0;
    }
    case 0x80019740u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80019740(a[0]); return 0;
    }
    case 0x8001AC88u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001AC88(a[0]);
    }
    case 0x8001AD38u:
    {
        return (uint32)sub_8001AD38();
    }
    case 0x8001AD98u:
    {
        return (uint32)native_cd_reset();
    }
    case 0x8001ADD8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001ADD8(a[0], a[1]);
    }
    case 0x8001AEE8u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001AEE8(a[0]);
    }
    case 0x8001AF88u:
    {
        return (uint32)sub_8001AF88();
    }
    case 0x8001B3E0u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001B3E0(a[0], a[1]);
    }
    case 0x8001B730u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_8001B730(a[0], a[1], a[2], a[3]);
    }
    case 0x8001BE24u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_8001BE24(a[0], a[1], a[2]);
    }
    case 0x8001CA78u:
    {
        sub_8001CA78(); return 0;
    }
    case 0x8001CAA8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001CAA8(a[0], a[1]);
    }
    case 0x8001CAD8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001CAD8(a[0], a[1]);
    }
    case 0x8001CB08u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001CB08(a[0]);
    }
    case 0x8001CB3Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001CB3C(a[0], a[1]);
    }
    case 0x8001CB9Cu:
    {
        return (uint32)sub_8001CB9C();
    }
    case 0x8001CBACu:
    {
        a[0] = va_arg(arguments, uint32);
        return sub_8001CBAC((uint16)a[0]);
    }
    case 0x8001CBC4u:
    {
        PsxCallbackDriver *driver = sub_8001CBC4();
        return driver ? callback_driver_guest_handle_native(driver) : 0;
    }
    case 0x8001CC9Cu:
    {
        return sub_8001CC9C();
    }
    case 0x8001CE6Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8001CE6C(a[0], a[1]);
    }
    case 0x8001D0CCu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        sub_8001D0CC(a[0], a[1]); return 0;
    }
    case 0x8001D0F0u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001D0F0(a[0]);
    }
    case 0x8001D180u:
    {
        return (uint32)sub_8001D180();
    }
    case 0x8001D1B0u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001D1B0(a[0]);
    }
    case 0x8001DFD4u:
    {
        sub_8001DFD4();
        return 0u;
    }
    case 0x8001E0ECu:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8001E0EC(a[0]);
    }
    case 0x8001F17Cu:
    {
        sub_8001F17C();
        return 0u;
    }
    case 0x8001F55Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_8001F55C(a[0], a[1], a[2]);
    }
    case 0x8001F67Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_8001F67C(a[0], a[1], a[2]);
    }
    case 0x8001F6ECu:
    {
        a[0] = va_arg(arguments, uint32);
        return sub_8001F6EC(a[0]);
    }
    case 0x8001FC28u:
        return (uint32)(sint32)sub_8001FC28((sint16)va_arg(arguments, uint32));
    case 0x8001F740u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_8001F740(a[0], a[1], a[2], a[3]);
    }
    case 0x8001FF08u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_8001FF08(a[0]);
        return 0u;
    }
    case 0x800203F8u:
    {
        sub_800203F8(); return 0u;
    }
    case 0x80020F48u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80020F48(a[0]);
    }
    case 0x800211C8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800211C8(a[0], a[1]);
    }
    case 0x80021388u:
    {
        sub_80021388();
        return 0u;
    }
    case 0x80021444u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = 0u;
        a[2] = 0u;
        if (a[0] == 2u || a[0] == 3u) a[1] = va_arg(arguments, uint32);
        if (a[0] == 3u) a[2] = va_arg(arguments, uint32);
        return (uint32)sub_80021444(a[0], a[1], a[2]);
    }
    case 0x800216C4u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800216C4(a[0], a[1]);
    }
    case 0x80021748u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_80021748(a[0], a[1], a[2]);
    }
    case 0x8002178Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8002178C(a[0], a[1]);
    }
    case 0x80021888u:
    {
        return (uint32)sub_80021888();
    }
    case 0x800218D8u:
    {
        return (uint32)sub_800218D8();
    }
    case 0x80022560u:
    {
        return (uint32)sub_80022560();
    }
    case 0x80022B9Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80022B9C(a[0], a[1]);
    }
    case 0x80022BBCu:
    {
        return (uint32)sub_80022BBC();
    }
    case 0x80022C54u:
    {
        return (uint32)sub_80022C54();
    }
    case 0x80022D34u:
    {
        return (uint32)native_cd_stop();
    }
    case 0x80022D74u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80022D74(a[0], a[1]);
    }
    case 0x80022DF0u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80022DF0(a[0]);
        return 0u;
    }
    case 0x80022DFCu:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80022DFC(a[0]);
        return 0u;
    }
    case 0x80022E08u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80022E08(a[0]);
        return 0u;
    }
    case 0x80022E14u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80022E14(a[0]);
        return 0u;
    }
    case 0x80022E20u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80022E20(a[0]);
    }
    case 0x80022E38u:
    {
        return (uint32)sub_80022E38();
    }
    case 0x80022E48u:
    {
        return (uint32)sub_80022E48();
    }
    case 0x80022E64u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80022E64(a[0], a[1]);
    }
    case 0x80022EA4u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80022EA4(a[0], a[1]);
    }
    case 0x8002307Cu:
    {
        return (uint32)sub_8002307C();
    }
    case 0x800233D4u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800233D4(a[0], a[1]);
    }
    case 0x800234E4u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800234E4(a[0], a[1]);
    }
    case 0x800236C8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800236C8(a[0], a[1]);
    }
    case 0x80023A3Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80023A3C(a[0], a[1]);
    }
    case 0x80023AD0u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80023AD0(a[0], a[1]);
    }
    case 0x80023B80u:
    {
        return (uint32)sub_80023B80();
    }
    case 0x80023BF8u:
    {
        return (uint32)sub_80023BF8();
    }
    case 0x80023C08u:
    {
        return (uint32)sub_80023C08();
    }
    case 0x80023C18u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        sub_80023C18(a[0], a[1]);
        return 0u;
    }
    case 0x80023C60u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        sub_80023C60(a[0], a[1]);
        return 0u;
    }
    case 0x80023CACu:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80023CAC(a[0]);
    }
    case 0x80023CDCu:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80023CDC(a[0]);
    }
    case 0x80023D0Cu:
    {
        return (uint32)sub_80023D0C();
    }
    case 0x80023D74u:
    {
        return (uint32)sub_80023D74();
    }
    case 0x80023F04u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80023F04(a[0]);
    }
    case 0x80024238u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80024238(a[0]);
    }
    case 0x80024328u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80024328(a[0], a[1]);
    }
    case 0x8002454Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8002454C(a[0], a[1]);
    }
    case 0x800247C8u:
    {
        return (uint32)sub_800247C8();
    }
    case 0x80025130u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80025130(a[0], a[1]);
    }
    case 0x800251D8u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_800251D8(a[0]);
    }
    case 0x800251F8u:
    {
        return (uint32)sub_800251F8();
    }
    case 0x80025298u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80025298(a[0]);
    }
    case 0x800252E0u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_800252E0(a[0]);
    }
    case 0x800253B8u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_800253B8(a[0]);
    }
    case 0x80025464u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80025464(a[0]);
    }
    case 0x80025528u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80025528(a[0]);
    }
    case 0x800266BCu:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_800266BC(a[0], sub_8001CC9C);
    }
    case 0x80026AB8u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80026AB8(a[0]);
    }
    case 0x80026AD8u:
    {
        return (uint32)sub_80026AD8();
    }
    case 0x8002703Cu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_8002703C(a[0], a[1]);
    }
    case 0x800272BCu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800272BC(a[0], a[1]);
    }
    case 0x80027584u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_80027584(a[0], a[1], a[2], a[3]);
    }
    case 0x80027990u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80027990(a[0]);
    }
    case 0x80027A18u:
    {
        return (uint32)sub_80027A18();
    }
    case 0x80027AECu:
    {
        return (uint32)sub_80027AEC();
    }
    case 0x80027BDCu:
    {
        return (uint32)sub_80027BDC();
    }
    case 0x80027DC8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_80027DC8(a[0], a[1], a[2], a[3]);
    }
    case 0x80028A74u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80028A74(a[0], a[1]);
    }
    case 0x80028AD4u:
    {
        return (uint32)sub_80028AD4();
    }
    case 0x80028BB0u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        sub_80028BB0(a[0], a[1], a[2]);
        return 0u;
    }
    case 0x80029420u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80029420(a[0]);
    }
    case 0x80029448u:
    {
        return (uint32)sub_80029448();
    }
    case 0x80029530u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return (uint32)sub_80029530(a[0], a[1], a[2], a[3]);
    }
    case 0x8002A8F0u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8002A8F0(a[0]);
    }
    case 0x8002ACD0u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8002ACD0(a[0]);
    }
    case 0x8002AD00u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8002AD00(a[0]);
    }
    case 0x8002ADFCu:
    {
        sub_8002ADFC();
        return 0u;
    }
    case 0x8002AE48u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_8002AE48(a[0]);
    }
    case 0x800362E8u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_800362E8(a[0], a[1], a[2]);
    }
    case 0x800363FCu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)native_load_file(a[0], a[1], a[2]);
    }
    case 0x80036AF8u:
    {
        return sub_80036AF8();
    }
    case 0x80036B20u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80036B20(a[0], a[1]);
    }
    case 0x80036BF0u:
    {
        a[0] = va_arg(arguments, uint32);
        return (uint32)sub_80036BF0(a[0]);
    }
    case 0x80036C14u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return (uint32)sub_80036C14(a[0], a[1], a[2]);
    }
    case 0x80036DA0u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        return sub_80036DA0(a[0], a[1]);
    case 0x80036DC4u:
        for (i = 0u; i < 4u; ++i) a[i] = va_arg(arguments, uint32);
        return sub_80036DC4(a[0], a[1], a[2], a[3]);
    case 0x80036E44u:
    {
        a[0] = va_arg(arguments, uint32);
        sub_80036E44(a[0]);
        return 0u;
    }
    case 0x80037060u:
    {
        sub_80037060();
        return 0u;
    }
    case 0x80037318u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)native_load_overlay(a[0], a[1]);
    }
    case 0x800374ECu:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_800374EC(a[0], a[1]);
    }
    case 0x80037BB4u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return (uint32)sub_80037BB4(a[0], a[1]);
    }
    case 0x80037C70u:
    {
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        sub_80037C70(a[0], a[1], a[2]);
        return 0;
    }
    case 0x8001874C:
        sub_8001874C(); return 0;
    case 0x8002B758:
        sub_8002B758(); return 0;
    case 0x80024880:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        sub_80024880(a[0], a[1], a[2], a[3]); return 0;
    case 0x80025150:
        a[0] = va_arg(arguments, uint32);
        return sub_80025150(a[0]);
    case 0x800251C4:
        a[0] = va_arg(arguments, uint32);
        return sub_800251C4(a[0]);
    case 0x80028B90:
        a[0] = va_arg(arguments, uint32);
        return sub_80028B90(a[0]);
    case 0x80017F54:
        return sub_80017F54();
    case 0x80019654:
        sub_80019654(); return 0;
    case 0x80020CE8:
        return (uint32)sub_80020CE8(va_arg(arguments, uint32));
    case 0x80022480u:
        a[0] = va_arg(arguments, uint32); a[1] = va_arg(arguments, uint32);
        sub_80022480(a[0], a[1]); return 0u;
    case 0x800224B0u:
        sub_800224B0(va_arg(arguments, uint32)); return 0u;
    case 0x8002A6F0u:
        return (uint32)sdk_atoi_guest(va_arg(arguments, uint32));
    case 0x80022530:
        sub_80022530(); return 0u;
    case 0x80022B7C:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80022B7C(a[0], a[1]);
    case 0x80025164:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80025164(a[0], a[1]);
    case 0x80025184:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80025184(a[0], a[1]);
    case 0x800251A4:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_800251A4(a[0], a[1]);
    case 0x8001880C:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return sub_8001880C(a[0], a[1], a[2]);
    case 0x80028B60:
        a[0] = va_arg(arguments, uint32);
        return sub_80028B60(a[0]);
    case 0x800191D0:
        return sub_800191D0();
    case 0x800218B0:
        return sub_800218B0();
    case 0x80024858:
        return sub_80024858();
    case 0x8002BA68:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_8002BA68(a[0], a[1]);
    case 0x8001AB90:
        a[0] = va_arg(arguments, uint32);
        return sub_8001AB90(a[0]);
    case 0x80024B84:
        a[0] = va_arg(arguments, uint32);
        return sub_80024B84(a[0]);
    case 0x80018754:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80018754(a[0], a[1]);
    case 0x800201A4:
        return sub_800201A4();
    case 0x80020158:
        return sub_80020158();
    case 0x800135F8:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_800135F8(a[0], a[1]);
    case 0x8001D054:
        return sub_8001D054();
    case 0x80024890:
        a[0] = va_arg(arguments, uint32);
        return sub_80024890(a[0]);
    case 0x8002334C:
        return sub_8002334C();
    case 0x8001AA90:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return sub_8001AA90(a[0], a[1], a[2]);
    case 0x80024C90:
        a[0] = va_arg(arguments, uint32);
        return sub_80024C90(a[0]);
    case 0x80024BBC:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80024BBC(a[0], a[1]);
    case 0x8002BFC8:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_8002BFC8(a[0], a[1]);
    case 0x800145DC:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return sub_800145DC(a[0], a[1], a[2]);
    case 0x8001449C:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        sub_8001449C(a[0], (sint16 *)psx_addr(a[1], 18u)); return a[1];
    case 0x80023950:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80023950(a[0], a[1]);
    case 0x8001B2E0:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return sub_8001B2E0(a[0], a[1], a[2], a[3]);
    case 0x8001B5C0:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return sub_8001B5C0(a[0], a[1], a[2]);
    case 0x8001B5B8:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_8001B5B8(a[0], a[1]);
    case 0x8001B888:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        sub_8001B888(a[0], a[1], a[2]); return 0u;
    case 0x80017900:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_80017900(a[0], a[1]);
    case 0x800184B8:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_800184B8(a[0], a[1]);
    case 0x80024914:
        a[0] = va_arg(arguments, uint32);
        return sub_80024914(a[0]);
    case 0x80024D38:
        a[0] = va_arg(arguments, uint32);
        return sub_80024D38(a[0]);
    case 0x8001F7AC:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return sub_8001F7AC(a[0], a[1], a[2]);
    case 0x8001F79C:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_8001F79C(a[0], a[1]);
    case 0x80014128:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        sub_80014128(a[0], (const MATRIX *)psx_addr(a[1], sizeof(MATRIX)), a[2], a[3]); return 0u;
    case 0x800125C4:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        a[4] = va_arg(arguments, uint32);
        a[5] = va_arg(arguments, uint32);
        return sub_800125C4(a[0], a[1], a[2], a[3], a[4], a[5]);
    case 0x80012D5C:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        return sub_80012D5C(a[0], a[1], a[2]);
    case 0x80011B48:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        a[2] = va_arg(arguments, uint32);
        a[3] = va_arg(arguments, uint32);
        return sub_80011B48(a[0], a[1], a[2], a[3]);
    case 0x80012FF8: {
        uint32 colors[3];
        for (i = 0; i < 4; ++i) a[i] = va_arg(arguments, uint32);
        for (i = 0; i < 3; ++i) colors[i] = r_u32(a[2] + i * 4);
        sub_80012FF8(a[0], a[1], a[3], colors);
        for (i = 0; i < 3; ++i) w_u32(a[2] + i * 4, colors[i]);
        return 0;
    }
    case 0x80013698:
        a[0] = va_arg(arguments, uint32);
        return sub_80013698(a[0]);
    case 0x8002B068:
        a[0] = va_arg(arguments, uint32);
        a[1] = va_arg(arguments, uint32);
        return sub_8002B068(a[0], a[1]);
    default:
        runtime_error("Unimplemented native call", address);
        return 0u;
    }
}

uint32 xport_libsnd_sequence_call(uint32 target, uint32 argc, const uint32 *arguments)
{

    runtime_error("Unavailable SDK/ABI boundary: xport_libsnd_sequence_call", target);
}
