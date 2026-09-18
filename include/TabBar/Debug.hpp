
#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include <utility>

class Debug
{
public:
    // -------------------------------------------------------------------------
    // ANSI Reset
    // -------------------------------------------------------------------------

    inline static constexpr const char* RESET = "\033[0m";


    // -------------------------------------------------------------------------
    // Text Colors
    // -------------------------------------------------------------------------

    inline static constexpr const char* BLACK   = "\033[30m";
    inline static constexpr const char* RED     = "\033[31m";
    inline static constexpr const char* GREEN   = "\033[32m";
    inline static constexpr const char* YELLOW  = "\033[33m";
    inline static constexpr const char* BLUE    = "\033[34m";
    inline static constexpr const char* MAGENTA = "\033[35m";
    inline static constexpr const char* CYAN    = "\033[36m";
    inline static constexpr const char* WHITE   = "\033[37m";


    // -------------------------------------------------------------------------
    // Bright Text Colors
    // -------------------------------------------------------------------------

    inline static constexpr const char* BRIGHT_BLACK   = "\033[90m";
    inline static constexpr const char* BRIGHT_RED     = "\033[91m";
    inline static constexpr const char* BRIGHT_GREEN   = "\033[92m";
    inline static constexpr const char* BRIGHT_YELLOW  = "\033[93m";
    inline static constexpr const char* BRIGHT_BLUE    = "\033[94m";
    inline static constexpr const char* BRIGHT_MAGENTA = "\033[95m";
    inline static constexpr const char* BRIGHT_CYAN    = "\033[96m";
    inline static constexpr const char* BRIGHT_WHITE   = "\033[97m";


    // -------------------------------------------------------------------------
    // Text Styles
    // -------------------------------------------------------------------------

    inline static constexpr const char* BOLD          = "\033[1m";
    inline static constexpr const char* DIM           = "\033[2m";
    inline static constexpr const char* ITALIC        = "\033[3m";
    inline static constexpr const char* UNDERLINE     = "\033[4m";
    inline static constexpr const char* BLINK         = "\033[5m";
    inline static constexpr const char* REVERSE       = "\033[7m";
    inline static constexpr const char* HIDDEN        = "\033[8m";
    inline static constexpr const char* STRIKETHROUGH = "\033[9m";


    // -------------------------------------------------------------------------
    // Background Colors
    // -------------------------------------------------------------------------

    inline static constexpr const char* BG_BLACK   = "\033[40m";
    inline static constexpr const char* BG_RED     = "\033[41m";
    inline static constexpr const char* BG_GREEN   = "\033[42m";
    inline static constexpr const char* BG_YELLOW  = "\033[43m";
    inline static constexpr const char* BG_BLUE    = "\033[44m";
    inline static constexpr const char* BG_MAGENTA = "\033[45m";
    inline static constexpr const char* BG_CYAN    = "\033[46m";
    inline static constexpr const char* BG_WHITE   = "\033[47m";


    // -------------------------------------------------------------------------
    // Bright Background Colors
    // -------------------------------------------------------------------------

    inline static constexpr const char* BG_BRIGHT_BLACK   = "\033[100m";
    inline static constexpr const char* BG_BRIGHT_RED     = "\033[101m";
    inline static constexpr const char* BG_BRIGHT_GREEN   = "\033[102m";
    inline static constexpr const char* BG_BRIGHT_YELLOW  = "\033[103m";
    inline static constexpr const char* BG_BRIGHT_BLUE    = "\033[104m";
    inline static constexpr const char* BG_BRIGHT_MAGENTA = "\033[105m";
    inline static constexpr const char* BG_BRIGHT_CYAN    = "\033[106m";
    inline static constexpr const char* BG_BRIGHT_WHITE   = "\033[107m";


    // -------------------------------------------------------------------------
    // Generic Output
    // -------------------------------------------------------------------------

    template <typename... Args>
    static void print(Args&&... args)
    {
        ((std::cout << std::forward<Args>(args)), ...);
    }


    template <typename... Args>
    static void println(Args&&... args)
    {
        ((std::cout << std::forward<Args>(args)), ...);
        std::cout << '\n';
    }


    template <typename... Args>
    static void printTo(std::ostream& stream, Args&&... args)
    {
        ((stream << std::forward<Args>(args)), ...);
    }


    template <typename... Args>
    static void printlnTo(std::ostream& stream, Args&&... args)
    {
        ((stream << std::forward<Args>(args)), ...);
        stream << '\n';
    }


    // -------------------------------------------------------------------------
    // Basic Colors
    // -------------------------------------------------------------------------

    template <typename... Args>
    static void black(Args&&... args)
    {
        colored(BLACK, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void red(Args&&... args)
    {
        colored(RED, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void green(Args&&... args)
    {
        colored(GREEN, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void yellow(Args&&... args)
    {
        colored(YELLOW, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void blue(Args&&... args)
    {
        colored(BLUE, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void magenta(Args&&... args)
    {
        colored(MAGENTA, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void cyan(Args&&... args)
    {
        colored(CYAN, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void white(Args&&... args)
    {
        colored(WHITE, std::forward<Args>(args)...);
    }


    // -------------------------------------------------------------------------
    // Bright Colors
    // -------------------------------------------------------------------------

    template <typename... Args>
    static void brightRed(Args&&... args)
    {
        colored(BRIGHT_RED, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void brightGreen(Args&&... args)
    {
        colored(BRIGHT_GREEN, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void brightYellow(Args&&... args)
    {
        colored(BRIGHT_YELLOW, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void brightBlue(Args&&... args)
    {
        colored(BRIGHT_BLUE, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void brightMagenta(Args&&... args)
    {
        colored(BRIGHT_MAGENTA, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void brightCyan(Args&&... args)
    {
        colored(BRIGHT_CYAN, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void brightWhite(Args&&... args)
    {
        colored(BRIGHT_WHITE, std::forward<Args>(args)...);
    }


    // -------------------------------------------------------------------------
    // Styles
    // -------------------------------------------------------------------------

    template <typename... Args>
    static void bold(Args&&... args)
    {
        styled(BOLD, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void dim(Args&&... args)
    {
        styled(DIM, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void italic(Args&&... args)
    {
        styled(ITALIC, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void underline(Args&&... args)
    {
        styled(UNDERLINE, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void reverse(Args&&... args)
    {
        styled(REVERSE, std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void strikethrough(Args&&... args)
    {
        styled(STRIKETHROUGH, std::forward<Args>(args)...);
    }


    // -------------------------------------------------------------------------
    // Log Levels
    // -------------------------------------------------------------------------

    template <typename... Args>
    static void trace(Args&&... args)
    {
        log(BRIGHT_BLACK, "[TRACE] ", std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void debug(Args&&... args)
    {
        log(BRIGHT_CYAN, "[DEBUG] ", std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void info(Args&&... args)
    {
        log(CYAN, "[INFO] ", std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void success(Args&&... args)
    {
        log(GREEN, "[OK] ", std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void warn(Args&&... args)
    {
        log(BRIGHT_YELLOW, "[WARN] ", std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void error(Args&&... args)
    {
        logError(BRIGHT_RED, "[ERROR] ", std::forward<Args>(args)...);
    }


    template <typename... Args>
    static void critical(Args&&... args)
    {
        logError(BG_BRIGHT_RED, "[CRITICAL] ",
                 std::forward<Args>(args)...);
    }


    // -------------------------------------------------------------------------
    // Flush
    // -------------------------------------------------------------------------

    static void flush()
    {
        std::cout.flush();
    }


private:

    Debug() = delete;


    template <typename... Args>
    static void colored(const char* color, Args&&... args)
    {
        std::cout << color;
        ((std::cout << std::forward<Args>(args)), ...);
        std::cout << RESET << '\n';
    }


    template <typename... Args>
    static void styled(const char* style, Args&&... args)
    {
        std::cout << style;
        ((std::cout << std::forward<Args>(args)), ...);
        std::cout << RESET << '\n';
    }


    template <typename... Args>
    static void log(
        const char* color,
        const char* prefix,
        Args&&... args)
    {
        std::cout << color
                  << prefix
                  << RESET;

        ((std::cout << std::forward<Args>(args)), ...);

        std::cout << '\n';
    }


    template <typename... Args>
    static void logError(
        const char* color,
        const char* prefix,
        Args&&... args)
    {
        std::cerr << color
                  << prefix
                  << RESET;

        ((std::cerr << std::forward<Args>(args)), ...);

        std::cerr << '\n';
    }
};
