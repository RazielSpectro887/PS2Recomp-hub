#pragma once
// PS2Recomp Hub — helpers de plataforma (Win32/UTF-8) e texto.
#include <string>

#if defined(_WIN32)
std::wstring Utf8ToWideText(const std::string& text);
bool FileExistsWide(const std::wstring& path);
std::string QuoteCommandArg(const std::string& arg);
std::string FindCMakeExe();
std::string WideToUtf8(const wchar_t* wide);
bool PickFileGeneric(const char* filter, std::string& outPath);
bool PickElfFile(std::string& outPath);
bool PickFolder(std::string& outPath);
#endif
std::string LowerAscii(std::string text);

