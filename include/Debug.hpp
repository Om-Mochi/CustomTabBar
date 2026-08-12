// Debug.hpp
#pragma once

#include <iostream>
#include <sstream>

class Debug
{
public:
    // Reset
    static constexpr const char* RESET = "\033[0m";

    // Text colors
    static constexpr const char* BLACK   = "\033[30m";
    static constexpr const char* RED     = "\033[91m";
    static constexpr const char* GREEN   = "\033[92m";
    static constexpr const char* YELLOW  = "\033[93m";
    static constexpr const char* BLUE    = "\033[94m";
    static constexpr const char* MAGENTA = "\033[95m";
    static constexpr const char* CYAN    = "\033[96m";
    static constexpr const char* WHITE   = "\033[97m";

    // Styles
    static constexpr const char* BOLD      = "\033[1m";
    static constexpr const char* DIM       = "\033[2m";
    static constexpr const char* UNDERLINE = "\033[4m";

private:
    template<typename... Args>
    static std::string join(Args&&... args)
    {
        std::stringstream ss;
        ((ss << args << " "), ...);
        return ss.str();
    }

public:
    template<typename... Args>
    static void red(Args&&... args)
    {
        std::cout << RED << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void green(Args&&... args)
    {
        std::cout << GREEN << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void yellow(Args&&... args)
    {
        std::cout << YELLOW << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void blue(Args&&... args)
    {
        std::cout << BLUE << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void magenta(Args&&... args)
    {
        std::cout << MAGENTA << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void cyan(Args&&... args)
    {
        std::cout << CYAN << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void white(Args&&... args)
    {
        std::cout << WHITE << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void bold(Args&&... args)
    {
        std::cout << BOLD << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void underline(Args&&... args)
    {
        std::cout << UNDERLINE << join(args...) << RESET << '\n';
    }

    template<typename... Args>
    static void error(Args&&... args)
    {
        std::cout << BOLD << RED
                  << "[ERROR] "
                  << RESET
                  << join(args...)
                  << '\n';
    }

    template<typename... Args>
    static void warn(Args&&... args)
    {
        std::cout << YELLOW
                  << "[WARN] "
                  << RESET
                  << join(args...)
                  << '\n';
    }

    template<typename... Args>
    static void info(Args&&... args)
    {
        std::cout << CYAN
                  << "[INFO] "
                  << RESET
                  << join(args...)
                  << '\n';
    }

    template<typename... Args>
    static void success(Args&&... args)
    {
        std::cout << GREEN
                  << "[OK] "
                  << RESET
                  << join(args...)
                  << '\n';
    }
};