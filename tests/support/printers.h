#pragma once

#include <ostream>

#include "ini_file/ini_parser.h"
#include "ini_file/ini_writer.h"

namespace ini_file {

/// Печать строки разбора в сообщениях GoogleTest.
inline void PrintTo(const ParseIssue& issue, std::ostream* output) {
    *output << "line " << issue.line << ": " << issue.message;
}

/// Печать документа в сообщениях GoogleTest: текст INI.
inline void PrintTo(const IniDocument& document, std::ostream* output) {
    *output << "\n" << to_ini_text(document);
}

}  // namespace ini_file
