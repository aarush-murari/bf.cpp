#ifndef INPUT_BUFF_H
#define INPUT_BUFF_H

#include <cstddef>
#include <string>

class InputBuff {
    public:
        explicit InputBuff(const std::string &fname);
        bool getChar(char &c);
        bool ungetChar();                       // rewind 1 position
        bool getString(std::string &s, size_t n);
        bool ungetString(size_t n);             // rewind n positions
        bool isEOF();
    private:
        std::string data_;
        std::size_t pos_ = 0;
};
#endif
