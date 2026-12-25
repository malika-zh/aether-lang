#include "aether.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main(int argc, char* argv[]) {
    bool dumpBytecode = false;
    std::string filePath;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--dump-bytecode") {
            dumpBytecode = true;
        } else if (filePath.empty()) {
            filePath = arg;
        } else {
            std::cerr << "Usage: aether [--dump-bytecode] <file.ae>\n";
            return 1;
        }
    }

    if (filePath.empty()) {
        std::cerr << "Usage: aether [--dump-bytecode] <file.ae>\n";
        return 1;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file " << filePath << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    try {
        auto tokens = aether::tokenize(source);
        aether::Parser parser(tokens, source);
        auto program = parser.parseProgram();

        aether::BytecodeCompiler compiler(source);
        aether::ProgramBytecode bytecode = compiler.compile(program);

        if (dumpBytecode) {
            aether::disassembleProgram(bytecode, std::cout);
        }

        aether::VM vm;
        vm.run(bytecode);
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }

    return 0;
}