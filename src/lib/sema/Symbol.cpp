#include <string>
#include "sema/Symbol.hpp"
//
// Created by jacka on 2024/12/2.
//
SymbolEntry::SymbolEntry(const std::__cxx11::basic_string<char> &variableName,
                         const std::__cxx11::basic_string<char> &kind, int level,
                         PTypeSharedPtr type,
                         const std::__cxx11::basic_string<char> &attribute) :
                         VariableName(variableName), Kind(kind),
                         Level(level), Type(type),
                         Attribute(attribute) {}

const std::string &SymbolEntry::getVariableName() const {
    return VariableName;
}

int SymbolEntry::getLevel() const {
    return Level;
}

PTypeSharedPtr SymbolEntry::getType() const {
    return Type;
}

const std::string &SymbolEntry::getAttribute() const {
    return Attribute;
}
