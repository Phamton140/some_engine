import re

# Clean up search.cpp - remove ALL debug code
with open('src/SOME.Search/search.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Remove the debug block
debug_pattern = re.compile(
    r'\s*// DEBUG: Check d4 occupancy.*?}\s*\n\s*\n',
    re.DOTALL
)
cleaned = debug_pattern.sub('\n', content)
with open('src/SOME.Search/search.cpp', 'w', encoding='utf-8') as f:
    f.write(cleaned)
print("search.cpp cleaned:", "DEBUG" not in cleaned)

# Clean up uci.cpp - remove debug cerr lines and integrity check loop, restore clean version
with open('src/SOME.UCI/uci.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

new_func = (
    'void UCIEngine::handlePosition(const std::string& line) {\n'
    '    std::istringstream iss(line);\n'
    '    std::string token;\n'
    '    iss >> token; // "position"\n'
    '\n'
    '    iss >> token; // "startpos" or "fen"\n'
    '\n'
    '    if (token == "startpos") {\n'
    '        m_board.setStartPos();\n'
    '        m_engine.tt().clear();\n'
    '        // Do NOT consume the next token here - we read "moves" below\n'
    '    } else if (token == "fen") {\n'
    '        m_engine.tt().clear();\n'
    '        std::string fenParts;\n'
    '        while (iss >> token && token != "moves") {\n'
    '            if (!fenParts.empty()) fenParts += \' \';\n'
    '            fenParts += token;\n'
    '        }\n'
    '        m_board.setFen(fenParts);\n'
    '        // token may now equal "moves"\n'
    '    }\n'
    '\n'
    '    // Advance to "moves" keyword if not already there\n'
    '    if (token != "moves") {\n'
    '        if (!(iss >> token) || token != "moves")\n'
    '            return;\n'
    '    }\n'
    '\n'
    '    // Apply every move in the list\n'
    '    while (iss >> token) {\n'
    '        Move m = parseMoveUCI(m_board, token);\n'
    '        if (!m.isNull())\n'
    '            m_board.applyMove(m);\n'
    '        else\n'
    '            SOME_LOG_DEBUG("UCI ERROR: No se pudo parsear: " + token);\n'
    '    }\n'
    '}\n'
    '\n'
)

pattern = re.compile(
    r'void UCIEngine::handlePosition.*?(?=void UCIEngine::handleGo)',
    re.DOTALL
)
m = pattern.search(content)
if m:
    new_content = content[:m.start()] + new_func + content[m.end():]
    with open('src/SOME.UCI/uci.cpp', 'w', encoding='utf-8') as f:
        f.write(new_content)
    print("uci.cpp cleaned OK")
else:
    print("uci.cpp: pattern not found!")
