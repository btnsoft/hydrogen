/* miniaudio and stb_vorbis (Ogg Vorbis), built once for the engine */
#define STB_VORBIS_HEADER_ONLY
#include "third_party/stb_vorbis.c"

#define MINIAUDIO_IMPLEMENTATION
#include "MiniAudio.h"

#undef STB_VORBIS_HEADER_ONLY
#include "third_party/stb_vorbis.c"
