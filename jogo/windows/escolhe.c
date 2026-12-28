/* Janela do Windows para o jogador apontar a ROM, quando ela nao foi achada sozinha. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include "escolhe.h"

bool escolhe_rom(char* c, int tam) { /* caminho em UTF-8 */
  WCHAR w[1024] = L"";
  OPENFILENAMEW o = { .lStructSize = sizeof o, .lpstrFilter = L"ROM do Super Nintendo (*.sfc, *.smc)\0*.sfc;*.smc\0Todos os arquivos\0*.*\0",
    .lpstrFile = w, .nMaxFile = 1024, .lpstrTitle = L"Onde está a ROM de Final Fantasy III (USA 1.0)?", .Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR };
  return GetOpenFileNameW(&o) && WideCharToMultiByte(CP_UTF8, 0, w, -1, c, tam, NULL, NULL) > 0;
}
