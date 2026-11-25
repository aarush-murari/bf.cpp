#include "input_buff/input_buff.h"
#include "lexer/lexer.h"
#include <stdexcept>
#include <system_error>
int main(int argc, char** argv) {
    if (argc <= 0) {
        throw std::errc::invalid_argument;
    }
    InputBuff in(argv[1]);
    Lexer *lexer = new Lexer(in);
    
    return 0;
}