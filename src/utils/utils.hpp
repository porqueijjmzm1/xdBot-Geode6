
#pragma once

#include "../includes.hpp"

class Utils {
public:
    // UTF-8 string -> filesystem path (wide on Windows, narrow elsewhere)
    static std::filesystem::path toPath(std::string const& str) {
#ifdef GEODE_IS_WINDOWS
        return std::filesystem::path(widen(str.c_str()));
#else
        return std::filesystem::path(str);
#endif
    }
    static std::string toLower(std::string str);

    static std::time_t getFileCreationTime(const std::filesystem::path& path);

    static std::string formatTime(std::time_t time);

    static std::string getTexture();

    static std::string getSimplifiedString(std::string str);

    static void setBackgroundColor(cocos2d::CCNodeRGBA* bg);

    static std::vector<std::string> splitByChar(std::string str, char splitChar);

    static int copyFile(const std::string& sourcePath, const std::string& destinationPath);
    
    static std::string narrow(const wchar_t* str);
    static inline auto narrow(const std::wstring& str) {
        return narrow(str.c_str());
    }

    static std::wstring widen(const char* str);
    static inline auto widen(const std::string& str) {
        return widen(str.c_str());
    }

};