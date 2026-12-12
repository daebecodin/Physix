#pragma once

#include <string>
#include <string_view>

namespace Physix::Plot::detail
{
    /**
     * @brief Escapes backslashes and line breaks in plot text.
     * @param text Text to prepare for the plot.
     * @return A copy with backslashes, newlines, and carriage returns escaped.
     */
    inline std::string plot_text(std::string_view text)
    {
        std::string result;
        for (const char character : text)
        {
            switch (character)
            {
                case '\\': result += "\\\\"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                default: result += character; break;
            }
        }
        return result;
    }
}
