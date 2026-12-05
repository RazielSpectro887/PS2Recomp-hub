// PS2Recomp Hub — sistema de idiomas (pt-BR padrão/en)
// Copyright (C) 2026 RazielSpectro887. Licença GPL-3.0. Baseado no PS2Recomp (ran-j).
#pragma once

#include <array>
#include <map>
#include <string>

// Sistema de idiomas do PS2Recomp Hub.
// - pt-BR é o idioma padrão (e fallback).
// - Toda string visível é uma chave com tradução pt-BR/en registrada em Language.cpp.
// - A escolha é persistida em hub_settings.ini (ao lado do executável).
namespace ps2xhub {

enum class Language {
    PtBR,
    PtPT,
    En,
    Es,
    ZhCN,
    JaJP,
};

// Modo da interface: Simples (padrão, intuitivo) ou Avançado (superconjunto explicado).
enum class UiMode {
    Simple,
    Advanced,
};

enum class ThemeMode {
    Dark,
    Light,
    Custom,
};

class LanguageManager {
public:
    // Lê a preferência salva (se houver). Padrão: pt-BR.
    void Init(const std::string& settingsPath);

    Language Current() const { return m_current; }
    void Set(Language language);
    bool IsEnglish() const { return m_current == Language::En; }

    UiMode Mode() const { return m_mode; }
    void SetMode(UiMode mode);
    bool IsAdvanced() const { return m_mode == UiMode::Advanced; }
    bool AdvancedTourSeen() const { return m_advancedTourSeen; }
    void MarkAdvancedTourSeen();

    // Preferências visuais (Settings) — lidas na inicialização e salvas a cada mudança.
    ThemeMode Theme() const { return m_theme; }
    void SetTheme(ThemeMode theme);
    float FontSize() const { return m_fontSize; }
    void SetFontSize(float size);
    const std::string& FontFile() const { return m_fontFile; }
    void SetFontFile(const std::string& fileName);
    float UiScale() const { return m_uiScale; }
    void SetUiScale(float scale);
    bool StartMaximized() const { return m_startMaximized; }
    void SetStartMaximized(bool value);
    int WindowWidth() const { return m_windowWidth; }
    int WindowHeight() const { return m_windowHeight; }
    void SetWindowSize(int width, int height);
    std::array<float, 4>& Accent() { return m_accent; }
    void SaveAccent();  // persiste a cor customizada atual

    // Traduz a chave; se não existir ou faltar tradução, volta ao pt-BR.
    const char* Tr(const char* key) const;

private:
    void PopulateEuropeanPortuguese();
    void PopulateSpanish();
    void PopulateChinese();
    void PopulateJapanese();
    void Save() const;
    const char* Lookup(const char* key, Language language) const;
    static const char* CodeOf(Language language);
    static Language LanguageOfCode(const std::string& code);
    // Idioma do sistema operacional (primeira execução, sem preferência salva).
    static Language DetectOsLanguage();

    Language m_current = Language::PtBR;
    UiMode m_mode = UiMode::Simple;
    bool m_advancedTourSeen = false;
    ThemeMode m_theme = ThemeMode::Dark;
    float m_fontSize = 18.0f;
    std::string m_fontFile = "Font_1.ttf";
    float m_uiScale = 1.0f;
    bool m_startMaximized = true;
    int m_windowWidth = 1280;
    int m_windowHeight = 800;
    std::array<float, 4> m_accent = {0.20f, 0.50f, 0.85f, 1.0f};
    std::string m_settingsPath;
    std::map<std::string, std::array<const char*, 2>> m_table;  // [0]=pt-BR, [1]=en
    // Overlays por idioma: chave ausente cai para pt-BR (nunca tela em branco).
    std::map<std::string, std::string> m_ptPT;
    std::map<std::string, std::string> m_es;
    std::map<std::string, std::string> m_zhCN;
    std::map<std::string, std::string> m_ja;
};

LanguageManager& Lang();

}  // namespace ps2xhub
