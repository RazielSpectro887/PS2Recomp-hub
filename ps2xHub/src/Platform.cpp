// PS2Recomp Hub — interface gráfica para o PS2Recomp (shell guiado, F2+).
// Copyright (C) 2026 RazielSpectro887. Licença GPL-3.0.
// Baseado no PS2Recomp (ran-j): https://github.com/ran-j/PS2Recomp
// Modo Simples por padrão; modo Avançado é superconjunto visível no topo, com explicação
// ao passar o mouse. Nenhuma função do PS2Recomp é executada ainda (análise vem na F2b).
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl2.h"

#include "Language.hpp"
#include "Version.hpp"
#include "HubState.hpp"
#include "HubInternal.hpp"
#include "Theme.hpp"
#include "Platform.hpp"

#include <SDL.h>
#include <SDL_opengl.h>
#include <SDL_syswm.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <map>
#include <unordered_map>
#include <cstdio>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#if defined(PS2X_HUB_LINKED_LIBS)
#include "ps2recomp/elf_analyzer.h"
#include "ps2recomp/elf_parser.h"
#include "ps2recomp/ps2_recompiler.h"
#include <toml.hpp>
#endif

#if defined(PS2X_HUB_HAS_TESTS)
#include "MiniTest.h"
extern void register_code_generator_tests();
extern void register_r5900_decoder_tests();
extern void register_elf_analyzer_tests();
extern void register_pad_input_tests();
extern void register_ps2_runtime_io_tests();
extern void register_ps2_runtime_kernel_tests();
extern void register_ps2_runtime_interrupt_tests();
extern void register_ps2_memory_tests();
extern void register_ps2_gs_tests();
extern void register_ps2_sif_rpc_tests();
extern void register_ps2_sif_dma_tests();
extern void register_ps2_recompiler_tests();
extern void register_ps2_runtime_expansion_tests();
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#endif


#if defined(_WIN32)
// Build & Run M2 (v0.1.5): configura e compila o ps2EntryRunner em subprocesso,
// com a saida inteira no painel de logs. So apresentacao/orquestracao: quem
// compila e o CMake/MSVC do fluxo original, com os mesmos flags do build-dist.
std::wstring Utf8ToWideText(const std::string& text) {
    if (text.empty()) return L"";
    const int len = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                        nullptr, 0);
    if (len <= 0) return L"";
    std::wstring wide(static_cast<std::size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), len);
    return wide;
}

bool FileExistsWide(const std::wstring& path) {
    const DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

std::string QuoteCommandArg(const std::string& arg) {
    std::string out = "\"";
    std::size_t backslashes = 0;
    for (const char c : arg) {
        if (c == '\\') {
            ++backslashes;
            continue;
        }
        if (c == '"') {
            out.append(backslashes * 2 + 1, '\\');
            out.push_back(c);
        } else {
            out.append(backslashes, '\\');
            out.push_back(c);
        }
        backslashes = 0;
    }
    out.append(backslashes * 2, '\\');
    out.push_back('"');
    return out;
}

std::string FindCMakeExe() {
    if (const char* envPath = std::getenv("CMAKE_EXE")) {
        if (*envPath != '\0' && FileExistsWide(Utf8ToWideText(envPath))) return envPath;
    }
    static const char* kRoots[] = {
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\BuildTools",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Professional",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Enterprise",
        "C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools",
        "C:\\Program Files\\CMake\\bin",
    };
    static const char* kSuffix[] = {
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\cmake.exe",
    };
    for (std::size_t i = 0; i < sizeof(kRoots) / sizeof(kRoots[0]); ++i) {
        const std::string candidate = std::string(kRoots[i]) + kSuffix[i];
        if (FileExistsWide(Utf8ToWideText(candidate))) return candidate;
    }
    return "cmake.exe";  // CreateProcess ainda procura no PATH
}
#endif

#if defined(_WIN32)
// Caminhos no Hub sao UTF-8 (formato do TOML). Os seletores ANSI devolviam CP1252,
// que o ConfigManager gravava cru no TOML — arquivo invalido p/ pastas com acento.
std::string WideToUtf8(const wchar_t* wide) {
    if (!wide || wide[0] == L'\0') return "";
    const int len = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return "";
    std::string utf8(static_cast<std::size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8.data(), len, nullptr, nullptr);
    utf8.resize(static_cast<std::size_t>(len - 1));
    return utf8;
}

bool PickFileGeneric(const char* filter, std::string& outPath) {
    // Filtro narrow (separado por \0, terminado por \0\0) -> wide, preservando os v's.
    std::size_t filterLen = 0;
    while (true) {
        if (filter[filterLen] == '\0') {
            if (filter[filterLen + 1] == '\0') {
                filterLen += 2;
                break;
            }
        }
        ++filterLen;
    }
    std::vector<wchar_t> wideFilter(filterLen + 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, filter, static_cast<int>(filterLen), wideFilter.data(),
                        static_cast<int>(wideFilter.size()));
    wchar_t buffer[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrTitle = L"PS2Recomp Hub";
    ofn.lpstrFilter = wideFilter.data();
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&ofn) != FALSE) {
        outPath = WideToUtf8(buffer);
        return !outPath.empty();
    }
    return false;
}

bool PickElfFile(std::string& outPath) {
    return PickFileGeneric(
        "Arquivos ELF (*.elf;*.77)\0*.elf;*.77\0Todos os arquivos (*.*)\0*.*\0", outPath);
}

bool PickFolder(std::string& outPath) {
    BROWSEINFOW bi{};
    bi.hwndOwner = GetActiveWindow();
    bi.lpszTitle = L"PS2Recomp Hub";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return false;
    wchar_t buffer[MAX_PATH] = L"";
    const bool ok = SHGetPathFromIDListW(pidl, buffer) != FALSE;
    CoTaskMemFree(pidl);
    if (ok) outPath = WideToUtf8(buffer);
    return ok && !outPath.empty();
}
#endif

std::string LowerAscii(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

