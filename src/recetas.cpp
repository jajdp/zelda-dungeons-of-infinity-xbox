// Los sombreadores, compilados por adelantado.
//
// En la Xbox el controlador gráfico compila cada sombreador la primera vez que se dibuja con él y no guarda nada entre dos
// arranques; si se le pide lo compilado para guardarlo aparte, pierde la gráfica. Los más grandes tardan de 2 a 13 segundos
// cada uno, con la imagen parada. Lo que se guarda aquí es DE QUÉ ESTÁ HECHA cada tubería (el código que da Mesa,
// su firma y sus ajustes): su receta. Al abrir el juego, unos hilos van haciéndolas todas, y cuando Mesa pide una ya está.
//
// Ni Mesa ni el juego saben nada de esto: se cambian dos entradas de la tabla del dispositivo de D3D12, que es la misma para
// todo el programa. De paso, lo que compila un contexto de OpenGL le sirve a otro, cosa que Mesa no hace.
//
// El archivo es una fila de trozos (Trozo): el código y las firmas, una vez cada uno, y las recetas, que los nombran por su
// resumen. Solo se añade al final, y si la consola corta a la mitad se pierde el último trozo y nada más. En el del paquete,
// un trozo L separa las que hacen falta para empezar a jugar de las que pueden esperar.
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "recetas.h"

void Apunta(const char *formato, ...);  // la pone el envoltorio: escribe en su registro

namespace {

using Bytes = std::vector<uint8_t>;

// ---- El archivo

struct Trozo {
  enum : uint32_t { kSemilla = 'S', kCodigo = 'C', kReceta = 'R', kLuego = 'L' };
  uint32_t que, largo;
  uint64_t clave;  // el resumen de lo que sigue
};

// Todo lo de una tubería que no es código ni nombres: sin huecos, para que dos iguales den el mismo resumen
struct Fija {
  uint64_t firma, vs, ps, ds, hs, gs;
  uint32_t mezcla[2 + 8 * 10], trama[11], fondo[14];
  uint32_t mascara, corte, topologia, destinos, formatos[8], profundidad, muestras, calidad, elementos, nada;
};
struct Elemento {
  char nombre[24];
  uint32_t indice, formato, ranura, sitio, clase, paso;
};
static_assert(std::has_unique_object_representations_v<Fija> && std::has_unique_object_representations_v<Elemento>);
static_assert(sizeof(D3D12_RASTERIZER_DESC) == sizeof(Fija::trama));

uint64_t Resumen(const void *datos, size_t largo) {
  const uint8_t *p = (const uint8_t *)datos;
  uint64_t r = 0x9E3779B97F4A7C15ull ^ largo;
  const auto mezcla = [&](uint64_t v) { r = (r ^ v) * 0xFF51AFD7ED558CCDull, r ^= r >> 32; };
  for (; largo >= 8; p += 8, largo -= 8) {
    uint64_t v;
    memcpy(&v, p, 8), mezcla(v);
  }
  uint64_t v = 0;
  memcpy(&v, p, largo), mezcla(v);
  return r;
}

// ---- Lo que hay

struct Tuberia {
  enum { kPendiente, kEnCurso, kHecha, kMala } estado = kPendiente;
  ID3D12PipelineState *hecha = nullptr;
  Bytes receta;
};

SRWLOCK g_llave = SRWLOCK_INIT;
CONDITION_VARIABLE g_aviso = CONDITION_VARIABLE_INIT, g_hay_nuevas = CONDITION_VARIABLE_INIT;
std::unordered_map<uint64_t, Bytes> g_codigo;  // también las firmas
std::unordered_map<uint64_t, Tuberia> g_tuberias;
std::vector<uint64_t> g_orden, g_por_largo;     // las de los archivos, en el orden en que se usaron y de más a menos código
std::vector<uint64_t> g_luego;                  // las del segundo grupo, que van detrás en las dos listas
size_t g_primeras;                              // cuántas hay del primero
std::unordered_map<uint64_t, HANDLE> g_al_fuego;  // lo que alguien compila ahora (EnComun), y su hilo si es de los de aquí. A la segunda sale solo
std::unordered_map<void *, uint64_t> g_firmas;    // de las que hace Mesa
std::unordered_map<uint64_t, ID3D12RootSignature *> g_propias;  // de las que se hacen aquí
std::vector<uint64_t> g_nuevas;                                 // para el archivo
std::unordered_set<uint64_t> g_guardado;                        // lo que ya está en alguno de los dos
ID3D12Device *g_dispositivo;
std::wstring g_archivo, g_marca;
int g_hilos, g_quedan;
ULONGLONG g_empezo;
struct {
  unsigned hechas, malas, pedidas, esperadas;
  double peor, ms_pedidas, ms_esperadas;
} g_cuenta;

struct Cierra {
  Cierra() { AcquireSRWLockExclusive(&g_llave); }
  ~Cierra() { ReleaseSRWLockExclusive(&g_llave); }
};

double Ahora() {
  static const double por_ms = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return f.QuadPart / 1000.0;
  }();
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return t.QuadPart / por_ms;
}

HRESULT(STDMETHODCALLTYPE *g_dibujo)(ID3D12Device *, const D3D12_GRAPHICS_PIPELINE_STATE_DESC *, REFIID, void **);
HRESULT(STDMETHODCALLTYPE *g_firma)(ID3D12Device *, UINT, const void *, SIZE_T, REFIID, void **);

// Lo que el controlador compila de verdad: el sombreador de puntos según en qué destinos escribe. Dos tuberías que tengan
// esto igual no se hacen a la vez, porque la segunda sale casi gratis cuando acaba la primera
uint64_t EnComun(const Fija &f) {
  uint64_t escribe = 0;
  for (uint32_t i = 0; i < f.destinos; i++) escribe |= (uint64_t)(f.mezcla[2 + 10 * i + 9] != 0) << i;
  return f.ps ? f.ps ^ escribe * 0x9E3779B97F4A7C15ull : 0;
}

// ---- De lo que pide Mesa a la receta, y al revés

// Con la llave echada, como todo lo que toca las listas
uint64_t Guarda(const void *datos, size_t largo) {
  if (!largo) return 0;
  const uint64_t clave = Resumen(datos, largo);
  if (Bytes &b = g_codigo[clave]; b.empty()) b.assign((const uint8_t *)datos, (const uint8_t *)datos + largo);
  return clave;
}

bool Anota(const D3D12_GRAPHICS_PIPELINE_STATE_DESC &d, Bytes &receta, Fija &f) {
  const auto firma = g_firmas.find(d.pRootSignature);
  if (firma == g_firmas.end() || d.StreamOutput.NumEntries || d.Flags || d.NodeMask) return false;
  memset(&f, 0, sizeof f);
  f.firma = firma->second;
  const auto codigo = [](const D3D12_SHADER_BYTECODE &c) { return Guarda(c.pShaderBytecode, c.BytecodeLength); };
  f.vs = codigo(d.VS), f.ps = codigo(d.PS), f.ds = codigo(d.DS), f.hs = codigo(d.HS), f.gs = codigo(d.GS);
  uint32_t *m = f.mezcla;
  *m++ = d.BlendState.AlphaToCoverageEnable, *m++ = d.BlendState.IndependentBlendEnable;
  for (const auto &r : d.BlendState.RenderTarget) {
    for (const uint32_t v : {(uint32_t)r.BlendEnable, (uint32_t)r.LogicOpEnable, (uint32_t)r.SrcBlend, (uint32_t)r.DestBlend, (uint32_t)r.BlendOp, (uint32_t)r.SrcBlendAlpha,
                             (uint32_t)r.DestBlendAlpha, (uint32_t)r.BlendOpAlpha, (uint32_t)r.LogicOp, (uint32_t)r.RenderTargetWriteMask}) *m++ = v;
  }
  memcpy(f.trama, &d.RasterizerState, sizeof f.trama);
  const auto &p = d.DepthStencilState;
  uint32_t *h = f.fondo;
  for (const uint32_t v : {(uint32_t)p.DepthEnable, (uint32_t)p.DepthWriteMask, (uint32_t)p.DepthFunc, (uint32_t)p.StencilEnable, (uint32_t)p.StencilReadMask, (uint32_t)p.StencilWriteMask,
                           (uint32_t)p.FrontFace.StencilFailOp, (uint32_t)p.FrontFace.StencilDepthFailOp, (uint32_t)p.FrontFace.StencilPassOp, (uint32_t)p.FrontFace.StencilFunc,
                           (uint32_t)p.BackFace.StencilFailOp, (uint32_t)p.BackFace.StencilDepthFailOp, (uint32_t)p.BackFace.StencilPassOp, (uint32_t)p.BackFace.StencilFunc}) *h++ = v;
  f.mascara = d.SampleMask, f.corte = d.IBStripCutValue, f.topologia = d.PrimitiveTopologyType, f.destinos = d.NumRenderTargets;
  for (UINT i = 0; i < d.NumRenderTargets; i++) f.formatos[i] = d.RTVFormats[i];
  f.profundidad = d.DSVFormat, f.muestras = d.SampleDesc.Count, f.calidad = d.SampleDesc.Quality, f.elementos = d.InputLayout.NumElements;
  receta.resize(sizeof f + f.elementos * sizeof(Elemento));
  memcpy(receta.data(), &f, sizeof f);
  for (UINT i = 0; i < f.elementos; i++) {
    const D3D12_INPUT_ELEMENT_DESC &e = d.InputLayout.pInputElementDescs[i];
    Elemento uno = {};
    if (strlen(e.SemanticName) >= sizeof uno.nombre) return false;
    strcpy(uno.nombre, e.SemanticName);
    uno.indice = e.SemanticIndex, uno.formato = e.Format, uno.ranura = e.InputSlot, uno.sitio = e.AlignedByteOffset, uno.clase = e.InputSlotClass, uno.paso = e.InstanceDataStepRate;
    memcpy(receta.data() + sizeof f + i * sizeof uno, &uno, sizeof uno);
  }
  return true;
}

HRESULT Haz(const Bytes &receta, ID3D12PipelineState **sale) {
  Fija f;
  memcpy(&f, receta.data(), sizeof f);
  D3D12_GRAPHICS_PIPELINE_STATE_DESC d = {};
  {
    Cierra c;
    const auto codigo = [](uint64_t clave, D3D12_SHADER_BYTECODE &de) {
      const auto b = g_codigo.find(clave);
      if (b != g_codigo.end()) de = {b->second.data(), b->second.size()};
      return !clave || b != g_codigo.end();
    };
    D3D12_SHADER_BYTECODE firma = {};
    if (!codigo(f.firma, firma) || !codigo(f.vs, d.VS) || !codigo(f.ps, d.PS) || !codigo(f.ds, d.DS) || !codigo(f.hs, d.HS) || !codigo(f.gs, d.GS)) return E_FAIL;
    ID3D12RootSignature *&mia = g_propias[f.firma];
    if (!mia) g_firma(g_dispositivo, 0, firma.pShaderBytecode, firma.BytecodeLength, IID_PPV_ARGS(&mia));
    if (!(d.pRootSignature = mia)) return E_FAIL;
  }
  const uint32_t *m = f.mezcla;
  d.BlendState.AlphaToCoverageEnable = *m++, d.BlendState.IndependentBlendEnable = *m++;
  for (auto &r : d.BlendState.RenderTarget) {
    r = {(BOOL)m[0], (BOOL)m[1], (D3D12_BLEND)m[2], (D3D12_BLEND)m[3], (D3D12_BLEND_OP)m[4], (D3D12_BLEND)m[5], (D3D12_BLEND)m[6], (D3D12_BLEND_OP)m[7], (D3D12_LOGIC_OP)m[8], (UINT8)m[9]};
    m += 10;
  }
  memcpy(&d.RasterizerState, f.trama, sizeof f.trama);
  const uint32_t *h = f.fondo;
  d.DepthStencilState = {(BOOL)h[0], (D3D12_DEPTH_WRITE_MASK)h[1], (D3D12_COMPARISON_FUNC)h[2], (BOOL)h[3], (UINT8)h[4], (UINT8)h[5],
                         {(D3D12_STENCIL_OP)h[6], (D3D12_STENCIL_OP)h[7], (D3D12_STENCIL_OP)h[8], (D3D12_COMPARISON_FUNC)h[9]},
                         {(D3D12_STENCIL_OP)h[10], (D3D12_STENCIL_OP)h[11], (D3D12_STENCIL_OP)h[12], (D3D12_COMPARISON_FUNC)h[13]}};
  d.SampleMask = f.mascara, d.IBStripCutValue = (D3D12_INDEX_BUFFER_STRIP_CUT_VALUE)f.corte, d.PrimitiveTopologyType = (D3D12_PRIMITIVE_TOPOLOGY_TYPE)f.topologia;
  d.NumRenderTargets = f.destinos;
  for (UINT i = 0; i < f.destinos; i++) d.RTVFormats[i] = (DXGI_FORMAT)f.formatos[i];
  d.DSVFormat = (DXGI_FORMAT)f.profundidad, d.SampleDesc = {f.muestras, f.calidad};
  std::vector<D3D12_INPUT_ELEMENT_DESC> elementos(f.elementos);
  const Elemento *e = (const Elemento *)(receta.data() + sizeof f);
  for (UINT i = 0; i < f.elementos; i++, e++)
    elementos[i] = {e->nombre, e->indice, (DXGI_FORMAT)e->formato, e->ranura, e->sitio, (D3D12_INPUT_CLASSIFICATION)e->clase, e->paso};
  d.InputLayout = {elementos.data(), f.elementos};
  return g_dibujo(g_dispositivo, &d, IID_PPV_ARGS(sale));
}

// ---- Lo que Mesa llama sin saberlo

HRESULT STDMETHODCALLTYPE Firma_Mia(ID3D12Device *d, UINT nodo, const void *datos, SIZE_T largo, REFIID que, void **sale) {
  const HRESULT r = g_firma(d, nodo, datos, largo, que, sale);
  if (SUCCEEDED(r) && sale && *sale) {
    Cierra c;
    g_firmas[*sale] = Guarda(datos, largo);
  }
  return r;
}

HRESULT STDMETHODCALLTYPE Dibujo_Mio(ID3D12Device *d, const D3D12_GRAPHICS_PIPELINE_STATE_DESC *que, REFIID riid, void **sale) {
  const double empieza = Ahora();
  Bytes receta;
  Fija f;
  AcquireSRWLockExclusive(&g_llave);
  if (!Anota(*que, receta, f)) {
    ReleaseSRWLockExclusive(&g_llave);
    return g_dibujo(d, que, riid, sale);
  }
  const uint64_t clave = Resumen(receta.data(), receta.size()), comun = EnComun(f);
  Tuberia &t = g_tuberias[clave];
  if (t.receta.empty()) t.receta = std::move(receta);
  bool espera = false;
  for (;; espera = true) {
    const auto otro = g_al_fuego.find(comun);
    if (t.estado != Tuberia::kEnCurso && (t.estado == Tuberia::kHecha || otro == g_al_fuego.end())) break;
    if (!espera && otro != g_al_fuego.end() && otro->second) SetThreadPriority(otro->second, THREAD_PRIORITY_ABOVE_NORMAL);
    SleepConditionVariableSRW(&g_aviso, &g_llave, INFINITE, 0);
  }
  HRESULT r = S_OK;
  if (t.estado != Tuberia::kHecha) {
    t.estado = Tuberia::kEnCurso;
    if (comun) g_al_fuego[comun] = nullptr;
    ReleaseSRWLockExclusive(&g_llave);
    ID3D12PipelineState *hecha = nullptr;
    const double desde = Ahora();
    r = g_dibujo(d, que, IID_PPV_ARGS(&hecha));
    AcquireSRWLockExclusive(&g_llave);
    t.hecha = hecha, t.estado = SUCCEEDED(r) ? Tuberia::kHecha : Tuberia::kMala;
    g_al_fuego.erase(comun);
    g_cuenta.pedidas++, g_cuenta.ms_pedidas += Ahora() - desde;
    WakeAllConditionVariable(&g_aviso);
    if (hecha && !g_guardado.count(clave)) g_nuevas.push_back(clave), WakeConditionVariable(&g_hay_nuevas);
  }
  if (espera) g_cuenta.esperadas++, g_cuenta.ms_esperadas += Ahora() - empieza;
  ID3D12PipelineState *const hecha = t.hecha;
  ReleaseSRWLockExclusive(&g_llave);
  if (const double ms = Ahora() - empieza; ms > 100) Apunta("recetas: %.0f ms de parón por una que %s (%zu bytes)", ms, espera ? "se estaba haciendo" : "no estaba", (size_t)que->PS.BytecodeLength);
  return hecha ? hecha->QueryInterface(riid, sale) : r;
}

// ---- Los hilos

// El primero va en el orden en que se usaron, que lo de la portada hace falta ya; los demás empiezan por las que más tardan.
// Nadie empieza el segundo grupo hasta que el primero está entero: le quitaría sitio a lo que el juego está esperando
DWORD WINAPI Hace(void *orden) {
  HANDLE yo;
  DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &yo, 0, FALSE, DUPLICATE_SAME_ACCESS);
  AcquireSRWLockExclusive(&g_llave);
  for (;;) {
    Tuberia *t = nullptr;
    uint64_t comun = 0;
    bool quedan = false;
    size_t mira = 0;
    for (const uint64_t clave : *(const std::vector<uint64_t> *)orden) {
      if (mira++ == g_primeras && quedan) break;
      Tuberia &una = g_tuberias[clave];
      quedan |= una.estado == Tuberia::kPendiente || una.estado == Tuberia::kEnCurso;
      if (una.estado != Tuberia::kPendiente) continue;
      Fija f;
      memcpy(&f, una.receta.data(), sizeof f);
      comun = EnComun(f);
      if (g_al_fuego.count(comun)) continue;
      t = &una;
      break;
    }
    if (!quedan) break;
    if (!t) {
      SleepConditionVariableSRW(&g_aviso, &g_llave, INFINITE, 0);
      continue;
    }
    t->estado = Tuberia::kEnCurso;
    if (comun) g_al_fuego[comun] = yo;
    ReleaseSRWLockExclusive(&g_llave);
    SetThreadPriority(yo, THREAD_PRIORITY_BELOW_NORMAL);
    ID3D12PipelineState *hecha = nullptr;
    const double desde = Ahora();
    const HRESULT r = Haz(t->receta, &hecha);
    const double ms = Ahora() - desde;
    AcquireSRWLockExclusive(&g_llave);
    t->hecha = hecha, t->estado = SUCCEEDED(r) ? Tuberia::kHecha : Tuberia::kMala;
    g_al_fuego.erase(comun);
    g_cuenta.hechas++, g_cuenta.malas += FAILED(r), g_cuenta.peor = std::max(g_cuenta.peor, ms);
    WakeAllConditionVariable(&g_aviso);
  }
  const bool ultimo = --g_quedan == 0;
  ReleaseSRWLockExclusive(&g_llave);
  CloseHandle(yo);
  if (!ultimo) return 0;
  Apunta("recetas: %u tuberías en %.1f s con %d hilos (%u malas; la más larga, %.1f s). Mientras, el juego esperó por %u (%.1f s) e hizo %u (%.1f s)", g_cuenta.hechas,
         (GetTickCount64() - g_empezo) / 1000.0, g_hilos, g_cuenta.malas, g_cuenta.peor / 1000, g_cuenta.esperadas, g_cuenta.ms_esperadas / 1000, g_cuenta.pedidas, g_cuenta.ms_pedidas / 1000);
  DeleteFileW(g_marca.c_str());
  return 0;
}

// Añade al archivo de la consola las que han salido nuevas. Sin prisa: nadie las espera hasta el próximo arranque
DWORD WINAPI Escribe(void *) {
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
  for (;;) {
    Bytes fila;
    AcquireSRWLockExclusive(&g_llave);
    while (g_nuevas.empty()) SleepConditionVariableSRW(&g_hay_nuevas, &g_llave, INFINITE, 0);
    const auto pon = [&](uint32_t que, uint64_t clave, const Bytes &b) {
      if (!g_guardado.insert(clave).second) return;
      const Trozo t = {que, (uint32_t)b.size(), clave};
      fila.insert(fila.end(), (const uint8_t *)&t, (const uint8_t *)(&t + 1));
      fila.insert(fila.end(), b.begin(), b.end());
    };
    for (const uint64_t clave : g_nuevas) {
      const Bytes &receta = g_tuberias[clave].receta;
      uint64_t partes[6];  // la firma y los cinco códigos: lo primero de Fija
      memcpy(partes, receta.data(), sizeof partes);
      for (const uint64_t c : partes) if (c) pon(Trozo::kCodigo, c, g_codigo[c]);
      pon(Trozo::kReceta, clave, receta);
    }
    g_nuevas.clear();
    ReleaseSRWLockExclusive(&g_llave);
    if (FILE *a = _wfopen(g_archivo.c_str(), L"ab")) fwrite(fila.data(), 1, fila.size(), a), fclose(a);
    Sleep(1000);  // vienen por grupos
  }
}

// Lee un archivo de recetas y dice hasta dónde está bien: 0 si es de un juego con otra semilla
size_t Lee(const std::wstring &ruta, Bytes &todo, uint64_t semilla) {
  todo.clear();
  FILE *a = _wfopen(ruta.c_str(), L"rb");
  if (!a) return 0;
  _fseeki64(a, 0, SEEK_END);
  todo.resize((size_t)_ftelli64(a));
  _fseeki64(a, 0, SEEK_SET);
  todo.resize(fread(todo.data(), 1, todo.size(), a));
  fclose(a);
  size_t i = 0;
  bool luego = false;
  for (Trozo t; i + sizeof t <= todo.size(); i += sizeof t + t.largo) {
    memcpy(&t, todo.data() + i, sizeof t);
    const uint8_t *const datos = todo.data() + i + sizeof t;
    if (t.largo > todo.size() - i - sizeof t || Resumen(datos, t.largo) != t.clave) break;
    if (t.que == Trozo::kSemilla) {
      if (t.largo != sizeof semilla || memcmp(datos, &semilla, sizeof semilla)) return 0;
    } else if (t.que == Trozo::kLuego) {
      luego = true;
    } else if (g_guardado.insert(t.clave).second) {
      if (t.que == Trozo::kCodigo) g_codigo[t.clave].assign(datos, datos + t.largo);
      else if (t.que == Trozo::kReceta && t.largo >= sizeof(Fija)) g_tuberias[t.clave].receta.assign(datos, datos + t.largo), (luego ? g_luego : g_orden).push_back(t.clave);
    }
  }
  return i;
}

}  // namespace

void Recetas_Abre(const std::wstring &semilla, const std::wstring &propias) {
  g_archivo = propias, g_marca = propias + L".haciendo";
  // Es el mismo dispositivo que luego recibe Mesa: hay uno por gráfica y programa
  if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&g_dispositivo)))) return Apunta("recetas: sin dispositivo");
  void **const tabla = *(void ***)g_dispositivo;
  const auto cambia = [&](int sitio, auto &antes, void *mia) {  // su sitio en ID3D12Device (d3d12.h)
    DWORD como;
    if (!VirtualProtect(tabla + sitio, sizeof(void *), PAGE_READWRITE, &como)) return false;
    antes = (std::remove_reference_t<decltype(antes)>)tabla[sitio], tabla[sitio] = mia;
    VirtualProtect(tabla + sitio, sizeof(void *), como, &como);
    return true;
  };
  if (!cambia(16, g_firma, (void *)Firma_Mia) || !cambia(10, g_dibujo, (void *)Dibujo_Mio)) return Apunta("recetas: no se pudo cambiar la tabla, error %lu", GetLastError());

  Bytes todo;
  Lee(semilla, todo, 0);
  const uint64_t de_la_semilla = Resumen(todo.data(), todo.size());
  const size_t del_paquete = g_orden.size(), bien = Lee(propias, todo, de_la_semilla);
  if (!bien || bien < todo.size()) {  // no hay, son de otra versión o el final quedó a medias
    if (FILE *a = _wfopen(propias.c_str(), L"wb")) {
      const Trozo t = {Trozo::kSemilla, sizeof de_la_semilla, Resumen(&de_la_semilla, sizeof de_la_semilla)};
      if (!bien) fwrite(&t, sizeof t, 1, a), fwrite(&de_la_semilla, sizeof de_la_semilla, 1, a);
      else fwrite(todo.data(), 1, bien, a);
      fclose(a);
    }
  }
  CloseHandle(CreateThread(nullptr, 0, Escribe, nullptr, 0, nullptr));
  Apunta("recetas: %zu del paquete, %zu para luego y %zu de esta consola", del_paquete, g_luego.size(), g_orden.size() - del_paquete);
}

void Recetas_Enciende(int hilos) {
  if (g_orden.empty() && g_luego.empty()) return;
  // Si la vez pasada no llegó a terminarlas, por esta vez se hacen según hagan falta: así una mala no impide abrir el juego
  if (GetFileAttributesW(g_marca.c_str()) != INVALID_FILE_ATTRIBUTES) {
    DeleteFileW(g_marca.c_str());
    return Apunta("recetas: la vez pasada se cortó a la mitad; esta vez no se adelantan");
  }
  if (FILE *a = _wfopen(g_marca.c_str(), L"wb")) fclose(a);
  g_empezo = GetTickCount64(), g_hilos = g_quedan = hilos;
  const auto largo = [](uint64_t clave) {
    uint64_t ps;
    memcpy(&ps, g_tuberias[clave].receta.data() + offsetof(Fija, ps), sizeof ps);
    return g_codigo[ps].size();
  };
  {
    Cierra c;  // otro contexto puede estar ya dibujando
    g_por_largo = g_orden, g_primeras = g_orden.size();
    for (std::vector<uint64_t> *lista : {&g_por_largo, &g_luego}) std::stable_sort(lista->begin(), lista->end(), [&](uint64_t a, uint64_t b) { return largo(a) > largo(b); });
    for (std::vector<uint64_t> *lista : {&g_por_largo, &g_orden}) lista->insert(lista->end(), g_luego.begin(), g_luego.end());
  }
  for (int i = 0; i < hilos; i++) CloseHandle(CreateThread(nullptr, 4 << 20, Hace, i ? &g_por_largo : &g_orden, 0, nullptr));
}
