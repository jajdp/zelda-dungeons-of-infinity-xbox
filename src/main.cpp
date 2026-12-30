// La entrada del juego en la Xbox (UWP). El juego es un programa SDL2 + OpenGL normal: su main() se compila con el
// nombre Juego_Main y se llama desde aquí, con todo lo que en el PC da por hecho ya preparado.
//
// 1. La carpeta del paquete es de solo lectura. El juego original (zeldadoi.port) se lee de ahí, con la variable
//    BEYOND_GAME, y todo lo que el juego escribe (partidas, ajustes, sombreadores, registro) va a LocalState, que se le da
//    con --data. Lo de «datos\iniciales» se copia allí solo si falta, para no pisar lo que el jugador haya ajustado;
//    antes, lo de «datos\XBOX_SCARLETT_AN» (Series X) o «XBOX_SCARLETT_LO» (Series S), con la calidad que aguanta.
// 2. En una consola no se ve la salida del programa: va a salida.txt y errores.txt, y arranque.txt cuenta el
//    arranque y las caídas. ritmo.txt dice cada 10 s a cuántas imágenes va; así se mide sin capturas, que frenan. El
//    propio juego escribe además log.txt.
// 3. Presentar en las primeras imágenes estropea el OpenGL de Mesa para siempre: las 32 primeras no se enseñan.
// 4. argumentos.txt, si existe en LocalState, le pasa opciones al juego (una por línea), y entorno.txt, variables
//    de entorno (CLAVE=valor). Sirven para probar desde el PC sin volver a instalar.
#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>
#include <vector>

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Display.h>
#include <winrt/Windows.Security.ExchangeActiveSyncProvisioning.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.ViewManagement.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "recetas.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

int Juego_Main(int argc, char **argv);
extern "C" {
// Las cabeceras las esconden a las aplicaciones de la Store, pero el sistema las tiene
__declspec(dllimport) PVOID WINAPI AddVectoredExceptionHandler(ULONG, PVECTORED_EXCEPTION_HANDLER);
__declspec(dllimport) USHORT WINAPI RtlCaptureStackBackTrace(ULONG, ULONG, PVOID *, PULONG);
}

static const ULONGLONG g_abierto = GetTickCount64();
static std::wstring g_datos, g_paquete;  // LocalState y la carpeta del paquete, con la barra al final

static std::string Utf8(const std::wstring &t) {
  std::string s(WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), nullptr, 0, nullptr, nullptr), 0);
  WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), s.data(), (int)s.size(), nullptr, nullptr);
  return s;
}

static void Escribe(const wchar_t *archivo, const char *formato, va_list lista) {
  if (g_datos.empty()) return;
  FILE *f = _wfopen((g_datos + archivo).c_str(), L"a");
  if (!f) return;
  fprintf(f, "%7.1f s  ", (GetTickCount64() - g_abierto) / 1000.0);
  vfprintf(f, formato, lista);
  fputc('\n', f);
  fclose(f);
}
void Apunta(const char *formato, ...) {
  va_list lista;
  va_start(lista, formato);
  Escribe(L"arranque.txt", formato, lista);
  va_end(lista);
}
static void Ritmo(const char *formato, ...) {
  va_list lista;
  va_start(lista, formato);
  Escribe(L"ritmo.txt", formato, lista);
  va_end(lista);
}

// ---- Lo que viaja en el paquete

static void CopiaLoQueFalte(const std::wstring &de, const std::wstring &a) {
  WIN32_FIND_DATAW d;
  HANDLE h = FindFirstFileExW((de + L"*").c_str(), FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  do {
    const std::wstring nombre = d.cFileName;
    if (nombre == L"." || nombre == L"..") continue;
    if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
      CreateDirectoryW((a + nombre).c_str(), nullptr);
      CopiaLoQueFalte(de + nombre + L"\\", a + nombre + L"\\");
      continue;
    }
    if (GetFileAttributesW((a + nombre).c_str()) != INVALID_FILE_ATTRIBUTES) continue;
    const bool bien = CopyFileW((de + nombre).c_str(), (a + nombre).c_str(), TRUE);
    const DWORD error = GetLastError();
    if (bien) SetFileAttributesW((a + nombre).c_str(), FILE_ATTRIBUTE_NORMAL), Apunta("copiado: %s", Utf8(nombre).c_str());
    else Apunta("NO se pudo copiar %s: error %lu", Utf8(nombre).c_str(), error);
  } while (FindNextFileW(h, &d));
  FindClose(h);
}

static std::vector<std::string> Lineas(const wchar_t *archivo) {
  std::vector<std::string> lineas;
  FILE *f = _wfopen((g_datos + archivo).c_str(), L"rb");
  if (!f) return lineas;
  for (char l[2048]; fgets(l, sizeof(l), f);) {
    l[strcspn(l, "\r\n")] = 0;
    if (*l && *l != '#') lineas.push_back(l);
  }
  fclose(f);
  return lineas;
}

// ---- Las caídas

static std::string Donde(const void *direccion) {
  HMODULE m = nullptr;
  wchar_t ruta[512] = L"(sin módulo)";
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)direccion, &m) && m)
    GetModuleFileNameW(m, ruta, 512);
  const wchar_t *nombre = wcsrchr(ruta, L'\\');
  char texto[600];
  snprintf(texto, sizeof(texto), "%s+0x%llX", Utf8(nombre ? nombre + 1 : ruta).c_str(), (unsigned long long)((const char *)direccion - (const char *)m));
  return texto;
}
static void Pila() {
  void *pila[24];
  const USHORT n = RtlCaptureStackBackTrace(2, 24, pila, nullptr);
  for (USHORT i = 0; i < n; i++) Apunta("    %s", Donde(pila[i]).c_str());
}
// Solo mira: lo que el juego o Mesa sepan recoger, lo siguen recogiendo ellos
static LONG CALLBACK Caida(EXCEPTION_POINTERS *e) {
  static long cuantas;
  const EXCEPTION_RECORD *r = e->ExceptionRecord;
  if (r->ExceptionCode < 0xC0000000 || r->ExceptionCode == 0xE06D7363 || InterlockedIncrement(&cuantas) > 12) return EXCEPTION_CONTINUE_SEARCH;
  Apunta("EXCEPCIÓN 0x%08lX en %s", r->ExceptionCode, Donde(r->ExceptionAddress).c_str());
  if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
    Apunta("    %s 0x%llX", r->ExceptionInformation[0] ? "escribiendo en" : "leyendo de", (unsigned long long)r->ExceptionInformation[1]);
  Pila();
  return EXCEPTION_CONTINUE_SEARCH;
}
// Sin esto, cualquier llamada del CRT con un argumento malo cierra el programa sin dejar rastro
static void Invalido(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t) {
  static long cuantas;
  if (InterlockedIncrement(&cuantas) > 12) return;
  Apunta("argumento inválido en el CRT");
  Pila();
}

// ---- Lo que el juego llama en lugar de lo de SDL (uwp.h)

// SDL se queda con el tamaño que se le pide aunque la consola no le haga caso, y el juego dibujaría en una esquina
extern "C" SDL_Window *Uwp_Ventana(const char *titulo, int x, int y, int ancho, int alto, Uint32 opciones) {
  try {
    const auto zona = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread().Bounds();
    const double escala = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
    ancho = (int)(zona.Width * escala + 0.5), alto = (int)(zona.Height * escala + 0.5);
    Apunta("pantalla: %.0f×%.0f a escala %.2f", zona.Width, zona.Height, escala);
  } catch (const winrt::hresult_error &e) {
    Apunta("no se sabe el tamaño de la pantalla: 0x%08X", (unsigned)e.code());
  }
  SDL_Window *ventana = SDL_CreateWindow(titulo, x, y, ancho, alto, opciones);
  if (!ventana) Apunta("sin ventana: %s", SDL_GetError());
  return ventana;
}

extern "C" void Uwp_Presenta(SDL_Window *ventana) {
  static unsigned presentadas, imagenes, largas, renglones;
  static LARGE_INTEGER frecuencia, antes, desde;
  static double peor;
  LARGE_INTEGER ahora;
  QueryPerformanceCounter(&ahora);
  if (++presentadas <= 32) {
    if (presentadas == 1) {
      QueryPerformanceFrequency(&frecuencia);
      const auto lee = (const char *(APIENTRY *)(unsigned))SDL_GL_GetProcAddress("glGetString");
      int ancho = 0, alto = 0;
      SDL_GL_GetDrawableSize(ventana, &ancho, &alto);
      if (lee) Apunta("OpenGL %s · %s · %d×%d", lee(0x1F02), lee(0x1F01), ancho, alto);
      Recetas_Enciende(5);
    }
    antes = desde = ahora;
    return;
  }
  SDL_GL_SwapWindow(ventana);
  const double ms = (ahora.QuadPart - antes.QuadPart) * 1000.0 / frecuencia.QuadPart, total = (ahora.QuadPart - desde.QuadPart) * 1000.0 / frecuencia.QuadPart;
  antes = ahora;
  imagenes++, largas += ms > 25, peor = ms > peor ? ms : peor;
  if (total < 10000) return;
  if (++renglones <= 3000)
    Ritmo("%5.1f imágenes por segundo, la más larga %.0f ms, %u de más de 25 ms", imagenes * 1000 / total, peor, largas);
  desde = ahora, imagenes = largas = 0, peor = 0;
}

// Sleep va a saltos de hasta 15 ms si nadie pide otra cosa, y una aplicación de la Store no puede pedirla
extern "C" void Uwp_Espera(Uint32 ms) {
  static thread_local HANDLE reloj = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER cuando;
  cuando.QuadPart = -10000LL * ms;
  if (reloj && SetWaitableTimer(reloj, &cuando, 0, nullptr, nullptr, FALSE)) WaitForSingleObjectEx(reloj, INFINITE, FALSE);
  else SDL_Delay(ms);
}

// SDL da 0 en la consola, y con menos de 4 GB el juego no prepara los sombreadores en un segundo contexto
extern "C" int Uwp_Memoria(void) { return (int)(winrt::Windows::System::MemoryManager::AppMemoryUsageLimit() >> 20); }

// ---- El arranque

// SDL lleva en la consola su propia lista de variables, que es la que mira el juego; Mesa mira la del sistema
static void Entorno(const std::string &nombre, const std::string &valor) {
  _putenv_s(nombre.c_str(), valor.c_str());
  SDL_setenv(nombre.c_str(), valor.c_str(), 1);
}

static void Prepara() {
  g_datos = std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path()) + L"\\";
  g_paquete = std::wstring(winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path()) + L"\\";
  MoveFileExW((g_datos + L"arranque.txt").c_str(), (g_datos + L"arranque-anterior.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
  MoveFileExW((g_datos + L"ritmo.txt").c_str(), (g_datos + L"ritmo-anterior.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
  const auto v = winrt::Windows::ApplicationModel::Package::Current().Id().Version();
  const winrt::Windows::Security::ExchangeActiveSyncProvisioning::EasClientDeviceInformation consola;
  Apunta("versión %u.%u.%u.%u en %s · %s", v.Major, v.Minor, v.Build, v.Revision, winrt::to_string(consola.SystemProductName()).c_str(), winrt::to_string(consola.SystemSku()).c_str());
  SYSTEM_INFO maquina;
  GetNativeSystemInfo(&maquina);
  Apunta("memoria para el juego: %d MB · %lu procesadores", Uwp_Memoria(), maquina.dwNumberOfProcessors);
  SetCurrentDirectoryW(g_datos.c_str());
  AddVectoredExceptionHandler(1, Caida);
  _set_invalid_parameter_handler(Invalido);
  // Con _wfreopen y no freopen_s, que no deja a nadie más leer el archivo mientras el juego está abierto
  if (_wfreopen((g_datos + L"salida.txt").c_str(), L"w", stdout)) setvbuf(stdout, nullptr, _IONBF, 0);
  if (_wfreopen((g_datos + L"errores.txt").c_str(), L"w", stderr)) setvbuf(stderr, nullptr, _IONBF, 0);
  const std::wstring suyo = g_paquete + L"datos\\" + std::wstring(consola.SystemSku()) + L"\\";  // lo de este modelo de consola
  CopiaLoQueFalte(suyo + L"iniciales\\", g_datos);
  CopiaLoQueFalte(g_paquete + L"datos\\iniciales\\", g_datos);
  Entorno("BEYOND_GAME", Utf8(g_paquete + L"datos\\juego"));
  Entorno("DO_NOT_TRACK", "1");  // ni pregunta por las estadísticas ni las envía
  Entorno("BEYOND_TITLE_SHADERS", "1");  // los sombreadores se enlazan en un segundo contexto, sin parar la imagen
  for (std::string &l : Lineas(L"entorno.txt")) {
    const size_t igual = l.find('=');
    if (igual == std::string::npos) continue;
    Entorno(l.substr(0, igual), l.substr(igual + 1));
    Apunta("entorno: %s", l.c_str());
  }
  Recetas_Abre(suyo + L"recetas.bin", g_datos + L"recetas.bin");
}

static int Arranca(int, char **) {
  Prepara();
  try {
    auto ventana = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread();
    ventana.Activate();  // sin esto la consola lo da por colgado
    ventana.PointerCursor(nullptr);
    using namespace winrt::Windows::UI::ViewManagement;
    ApplicationView::GetForCurrentView().SetDesiredBoundsMode(ApplicationViewBoundsMode::UseCoreWindow);
  } catch (const winrt::hresult_error &e) {
    Apunta("la ventana: 0x%08X", (unsigned)e.code());
  }
  SDL_SetHint(SDL_HINT_WINRT_HANDLE_BACK_BUTTON, "1");  // si no, el botón B puede sacar del juego
  SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");           // el mando llega por Windows.Gaming.Input

  std::vector<std::string> opciones = {"beyond", "--data", Utf8(g_datos.substr(0, g_datos.size() - 1))};
  for (std::string &o : Lineas(L"argumentos.txt")) Apunta("opción: %s", o.c_str()), opciones.push_back(o);
  std::vector<char *> argv;
  for (std::string &o : opciones) argv.push_back(o.data());
  argv.push_back(nullptr);
  try {
    const int r = Juego_Main((int)opciones.size(), argv.data());
    Apunta("el juego terminó con %d", r);
    return r;
  } catch (const std::exception &e) {
    Apunta("excepción sin recoger: %s", e.what());
  } catch (const winrt::hresult_error &e) {
    Apunta("excepción sin recoger: 0x%08X", (unsigned)e.code());
  }
  return 1;
}

int CALLBACK WinMain(HINSTANCE, HINSTANCE, LPSTR, int) { return SDL_WinRTRunApp(Arranca, nullptr); }
