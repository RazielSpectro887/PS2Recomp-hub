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
    En,
};

// Modo da interface: Simples (padrão, intuitivo) ou Avançado (superconjunto explicado).
enum class UiMode {
    Simple,
    Advanced,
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

    // Traduz a chave; se não existir ou faltar tradução, volta ao pt-BR.
    const char* Tr(const char* key) const;

private:
    void Save() const;
    const char* Lookup(const char* key, Language language) const;

    Language m_current = Language::PtBR;
    UiMode m_mode = UiMode::Simple;
    std::string m_settingsPath;
    std::map<std::string, std::array<const char*, 2>> m_table;  // [0]=pt-BR, [1]=en
};

LanguageManager& Lang();

}  // namespace ps2xhub
