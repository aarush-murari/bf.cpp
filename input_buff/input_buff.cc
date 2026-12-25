#include "input_buff.h"
#include <fstream>
#include <ios>
#include <stdexcept>

InputBuff::InputBuff(const std::string &fname) {
    std::ifstream in(fname, std::ios::binary | std::ios::ate);
    if (!in) {
        throw std::runtime_error("Failed to open file: " + fname);
    }
    std::streamoff fsize = in.tellg();
    if (fsize < 0) {
        throw std::runtime_error("Failed to determine file size: " + fname);
    }
    
    data_.resize(static_cast<std::size_t>(fsize));
        
    if (!in.seekg(0, std::ios::beg)) {
        throw std::runtime_error("Failed to seek file: " + fname);
    }
    
    if (!data_.empty() && !in.read(data_.data(), static_cast<std::streamsize>(data_.size()))) {
        throw std::runtime_error("Failed to read file: " + fname);
    }
}

bool InputBuff::getChar(char &c) {
    if (pos_ >= data_.size()) return false;
    c = data_[pos_++];
    return true; 
}

bool InputBuff::getString(std::string &s, std::size_t n) {
    if (n > data_.size() - pos_) return false;
    s.append(data_, pos_, n);
    pos_ += n;
    return true;
}

bool InputBuff::ungetChar() {
    return ungetString(1);
}

bool InputBuff::ungetString(std::size_t n) {
    if (n > pos_) return false;  // past start: leave pos_ unchanged
    pos_ -= n;
    return true;
}

bool InputBuff::isEOF() {
    return pos_ >= data_.size();
}
