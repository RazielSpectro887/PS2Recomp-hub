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
#include "Shell.hpp"
#include "Jobs.hpp"  // ValidateElf no drag-and-drop do loop principal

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

namespace {

// Captura cout/cerr para o painel de logs (mesmo padrão provado no ps2xStudio).
class LogRedirector : public std::stringbuf {
public:
    LogRedirector(std::vector<std::string>& target, std::mutex& mtx, std::atomic<std::size_t>& ver)
        : m_logs(target), m_mutex(mtx), m_version(ver) {}

    int sync() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::string line = str();
        // Remove sequências ANSI (cores do MiniTest) para o log ficar legível.
        std::string cleaned;
        cleaned.reserve(line.size());
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '\x1b') {
                std::size_t j = i + 1;
                if (j < line.size() && line[j] == '[') {
                    ++j;
                    while (j < line.size() && !(line[j] >= '@' && line[j] <= '~')) ++j;
                    i = j;
                }
                continue;
            }
            cleaned.push_back(line[i]);
        }
        line.swap(cleaned);
        if (!line.empty() && line.back() == '\n') line.pop_back();
        if (!line.empty()) {
            m_logs.push_back(line);
            // Proteção de memória: recompilações grandes podem gerar dezenas de milhares
            // de linhas; mantemos só a janela recente.
            if (m_logs.size() > 10000) {
                m_logs.erase(m_logs.begin(), m_logs.begin() + 5000);
            }
            m_version.fetch_add(1);
        }
        str("");
        return 0;
    }

private:
    std::vector<std::string>& m_logs;
    std::mutex& m_mutex;
    std::atomic<std::size_t>& m_version;
};

}  // namespace

namespace {

void LoadHubFonts(ImGuiIO& io, const std::string& basePath) {
    ImFont* primary = nullptr;
    if (!basePath.empty()) {
        primary = io.Fonts->AddFontFromFileTTF((basePath + ps2xhub::Lang().FontFile()).c_str(),
                                               ps2xhub::Lang().FontSize());
    }
    if (!primary) io.Fonts->AddFontDefault();

    // Mescla fonte CJK do sistema (Microsoft YaHei/SimSun) para os glifos do chinês.
    // Sem isto, o chinês viraria caixas vazias — tradução sem glifo é teatro.
    static const ImWchar kCjkRanges[] = {0x4E00, 0x9FFF, 0x3400, 0x4DBF, 0x3000, 0x30FF,
                                         0xFF00, 0xFFEF, 0xFF65, 0xFF9F, 0};
    const char* candidatesJa[] = {"C:\\Windows\\Fonts\\YuGothR.ttc",
                                  "C:\\Windows\\Fonts\\msyh.ttc", "C:\\Windows\\Fonts\\simsun.ttc"};
    const char* candidatesZh[] = {"C:\\Windows\\Fonts\\msyh.ttc", "C:\\Windows\\Fonts\\simsun.ttc",
                                  "C:\\Windows\\Fonts\\YuGothR.ttc"};
    const bool japanese = ps2xhub::Lang().Current() == ps2xhub::Language::JaJP;
    const char* const* candidates = japanese ? candidatesJa : candidatesZh;
    for (int ci = 0; ci < 3; ++ci) {
        const char* path = candidates[ci];
        std::error_code ec;
        if (!std::filesystem::exists(path, ec)) continue;
        ImFontConfig cfg{};
        cfg.MergeMode = true;
        cfg.PixelSnapH = true;
        if (io.Fonts->AddFontFromFileTTF(path, ps2xhub::Lang().FontSize(), &cfg, kCjkRanges)) {
            break;
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "SDL_Init falhou: %s\n", SDL_GetError());
        return 1;
    }

    std::string basePath;
    if (char* base = SDL_GetBasePath()) {
        basePath = base;
        SDL_free(base);
    }
    ps2xhub::Lang().Init(basePath + "hub_settings.ini");

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Tamanho inicial (das preferências) limitado ao monitor atual.
    int initialW = ps2xhub::Lang().WindowWidth();
    int initialH = ps2xhub::Lang().WindowHeight();
    SDL_DisplayMode displayMode{};
    if (SDL_GetCurrentDisplayMode(0, &displayMode) == 0) {
        if (displayMode.w > 0 && initialW > displayMode.w) initialW = displayMode.w;
        if (displayMode.h > 0 && initialH > displayMode.h) initialH = displayMode.h;
    }

    SDL_WindowFlags windowFlags = static_cast<SDL_WindowFlags>(
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (ps2xhub::Lang().StartMaximized()) {
        windowFlags = static_cast<SDL_WindowFlags>(windowFlags | SDL_WINDOW_MAXIMIZED);
    }

    SDL_Window* window = SDL_CreateWindow(
        "PS2Recomp Hub", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        initialW, initialH, windowFlags);
    if (window) {
        // Nunca menor que isto: o layout respira em qualquer monitor.
        SDL_SetWindowMinimumSize(window, 960, 600);
    }
#if defined(_WIN32)
    if (window) {
        // Icone proprio na janela/barra de tarefas (recurso 1 de ps2xHub.rc).
        SDL_SysWMinfo wmInfo{};
        SDL_VERSION(&wmInfo.version);
        if (SDL_GetWindowWMInfo(window, &wmInfo)) {
            HICON hubIcon = static_cast<HICON>(
                LoadImageW(nullptr, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_SHARED));
            if (hubIcon) {
                SendMessageW(wmInfo.info.win.window, WM_SETICON, ICON_SMALL,
                             reinterpret_cast<LPARAM>(hubIcon));
                SendMessageW(wmInfo.info.win.window, WM_SETICON, ICON_BIG,
                             reinterpret_cast<LPARAM>(hubIcon));
            }
        }
    }
#endif
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow falhou: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        std::fprintf(stderr, "SDL_GL_CreateContext falhou: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(window, glContext);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = nullptr;

    LoadHubFonts(io, basePath);
    io.FontGlobalScale = ps2xhub::Lang().UiScale();

    ApplyTheme();

    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 130");

    HubUiState state;
    state.exeDir = basePath;
    state.showAdvancedWelcome =
        ps2xhub::Lang().IsAdvanced() && !ps2xhub::Lang().AdvancedTourSeen();
    state.configPath = basePath + "config.toml";
    if (!basePath.empty()) {
        std::snprintf(state.outputBuffer, sizeof(state.outputBuffer), "%soutput", basePath.c_str());
    }

    // Captura cout/cerr (logs das libs) para o painel — instalado antes do loop.
    auto redirector = std::make_unique<LogRedirector>(state.logs, state.mutex, state.logVersion);
    std::streambuf* oldCout = std::cout.rdbuf(redirector.get());
    std::streambuf* oldCerr = std::cerr.rdbuf(redirector.get());

    bool done = false;

    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event) != 0) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) done = true;
            if (event.type == SDL_DROPFILE && event.drop.file != nullptr) {
                ValidateElf(event.drop.file, state.elf);
                SDL_free(event.drop.file);
            }
        }

        // Reconstrução de fonte adiada: nunca mexer no atlas dentro do frame.
        if (state.fontRebuildPending) {
            state.fontRebuildPending = false;
            io.Fonts->Clear();
            LoadHubFonts(io, basePath);
            io.Fonts->Build();
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        DrawMainWindow(state, io.Framerate);

        ImGui::Render();
        glViewport(0, 0, static_cast<int>(io.DisplaySize.x), static_cast<int>(io.DisplaySize.y));
        glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    if (state.worker.valid()) {
        state.worker.wait();
    }
    std::cout.rdbuf(oldCout);
    std::cerr.rdbuf(oldCerr);
    redirector.reset();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
