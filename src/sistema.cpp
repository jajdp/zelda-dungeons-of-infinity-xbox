// Lo mínimo en lugar de los cuatro archivos de engine\system que hablan con partes de Windows que la consola no tiene:
// hdr_windows.cpp, hdr_display_windows.cpp y hdr_way.cpp (las pantallas con HDR, por Direct3D) y download_windows.cpp
// (WinHTTP). Aquí no hay HDR, y nada se descarga ni se envía: ni versiones nuevas ni estadísticas.
#include <memory>

#include "system/hdr_display.h"
#include "system/hdr_screen.h"
#include "system/hdr_way.h"
#include "system/loading_thread.h"

namespace beyond {

bool has_hdr_display() { return false; }
HdrDisplay look_at_hdr_display(SDL_Window *) { return {}; }
bool is_hdr_possible() { return false; }
bool fits_hdr_context() { return true; }
std::unique_ptr<HdrWay> make_hdr_way() { return std::make_unique<HdrScreen>(); }

Download::Problem load(Download::Connection::System &) { return Download::Problem::kNoWay; }

}  // namespace beyond
