#pragma once
/* miniaudio with the engine's options: everything that includes it must see the same ones */
#if defined(__APPLE__)
/* link the frameworks instead of loading them at run time, which notarization rejects */
#define MA_NO_RUNTIME_LINKING
#endif
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_RESOURCE_MANAGER
#include "third_party/miniaudio.h"
