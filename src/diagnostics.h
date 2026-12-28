#ifndef MOH_DIAGNOSTICS_H
#define MOH_DIAGNOSTICS_H

#include "psx.h"
#include "xport_trace.h"

typedef struct
{
    uint32 count, next;
    PsxFormatArgumentKind kinds[3];
    PsxFormatArgument values[3];
} FORMAT_ARGUMENTS;

__declspec(noreturn) void runtime_error(const char *operation, uint32 address);
void log_message(const char *text);
void log_pad_mode(uint32 success, uint32 pad_idx);
void log_parameters(void);
void fatal_gradient_scr(uint32 category, uint32 code);
sint8 game_lowercase(uint32 character);
sint32 format_read_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument);

#endif
