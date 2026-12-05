#include "batch.h"

/* semantic continuation entries retain incoming module and data addresses */

/* original SLUS_009.74 sha256 08e6726bf4d8801b292608756c3d7f97a4fbb1886b3266f711b7d4764e2b7164 */
void sub_800372C8(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x800372C8, "SLUS_009.74");
    w_u32(state_base + 0x98, 3);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}

/* original SLUS_009.74 sha256 4167f194b294c7359f7c09ca4b9e79249d877c95e6cb3b88148ea4faa721c432 */
void sub_800372D4(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x800372D4, "SLUS_009.74");
    w_u32(state_base + 0x98, 1);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}

/* original SLUS_009.74 sha256 3c56ccc1361c2d472391f311ef80cc17c5f962139db3e8bfd319a926f198b9d4 */
void sub_800372E0(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x800372E0, "SLUS_009.74");
    w_u32(state_base + 0x98, 2);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}

/* original SLUS_009.74 sha256 2e0ba8d031d1ce5e1fab78641f204e606343f688d3efaa18c9b8a6cd0b989593 */
void sub_800372EC(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x800372EC, "SLUS_009.74");
    w_u32(state_base + 0x98, 5);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}

/* original SLUS_009.74 sha256 903ef747714d09b140c812a58e1f9d4c5ec21377ee7d835857de04793c1b18eb */
void sub_800372F8(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x800372F8, "SLUS_009.74");
    w_u32(state_base + 0x98, 4);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}

/* original SLUS_009.74 sha256 d447c47ac8d990e85e27bf9b72ad162bf8047c0be9ade994b585a5f9c112b789 */
void sub_80037304(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x80037304, "SLUS_009.74");
    w_u32(state_base + 0x98, 0);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}

/* original SLUS_009.74 sha256 4fe2141f5ddb167cc72f20e6d443dde26e9d9504b26c4b62d6c97af2d6ce81c1 */
void sub_8003730C(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    FUNCTION_MARKER(0x8003730C, "SLUS_009.74");
    w_u32(state_base + 0x98, 6);
    main_loop_native(module, state_base, pad_buffers, module_records, diagnostic_format);
}
