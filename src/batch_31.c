#include "batch.h"
#include "game_draft_signatures.h"

void sub_8004DE10(void)
{
    FUNCTION_MARKER(0x8004DE10, "LEVEL.BIN");
    /* TODO: guest printf boundary remains permitted fail-fast */
    draft_missing_call(0x80015B28, 0x8003A374);
    PadStopCom();
}
