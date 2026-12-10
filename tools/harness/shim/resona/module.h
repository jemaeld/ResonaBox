// Desktop stand-in for <resona/module.h>, only for tools/harness: just the parameter table type.
#pragma once
#include <stdint.h>
typedef struct { const char *name; float min, max, def; const char *unit; } resona_param;
