#ifndef HW4_UESER_FURINA_SYMBOL_HPP
#define HW4_UESER_FURINA_SYMBOL_HPP
#include <string>
#include <vector>
#include <stack>
#include <unordered_map>
#include "AST/PType.hpp"


class SymbolEntry {
public:
    SymbolEntry(const std::string &variableName, const std::string &kind, int level, PTypeSharedPtr type,
                const std::string &attribute);
    void alterVariableName(const std::string &variableName){
        VariableName = variableName;
    }
    void alterAttribute(const std::string &attribute){
        Attribute = attribute;
    }
    void alterKind(const std::string &kind){
        Kind = kind;
    }
    void addAttribute(const std::string &attribute){
        Attribute += Attribute.empty() ? attribute :", "+attribute;
    }
    void alterType(PTypeSharedPtr type){
        Type = type;
    }
    std::string const &getKind(){
        return Kind;
    }
    void setSementicTrue(){
        skip_sementic = true;
    }
    bool skipSementic(){
        return skip_sementic;
    }
    const std::string &getVariableName() const;
    int getLevel() const;
    PTypeSharedPtr getType() const;
    const std::string &getAttribute() const;

private:
    std::string VariableName;
    std::string Kind;
    int Level;
    PTypeSharedPtr Type;
    std::string Attribute;
    bool skip_sementic = false;
};

class SymbolTable {

public:
    void addSymbol(const std::string &variableName, const std::string &kind, int level, PTypeSharedPtr type,
                   const std::string &attribute){
        entries.emplace_back(variableName,kind,level,type,attribute);
    }

    SymbolEntry* alterSymbolBack(){
        return &entries.back();
    }
    std::vector<SymbolEntry>* getEntries (){
        return &entries;
    }
private:
    std::vector<SymbolEntry> entries;
};

class SymbolManager {
public:
    void pushScope(SymbolTable *new_scope){
        tables.emplace_back(new_scope);
    }
    void popScope(){
        tables.pop_back();
    }
    SymbolTable* getSymbolTable(){
        return tables.back();
    }
    int getLevel(){
        return tables.size()-1;
    }
    SymbolEntry* currentLevelNameUsed(std::string target){
        for(auto &item1 :*tables[getLevel()]->getEntries()){
            if(item1.getVariableName() == target){
                return &item1;
            }
        }
        return nullptr;
    }
    SymbolEntry* allLevelNameUsed(std::string target){
        for(int i= getLevel(); i>=0;i--){
            for(auto &item :*tables[i]->getEntries()){
                if(item.getVariableName() == target){
                    return &item;
                }
            }
        }
        return nullptr;
    }

private:
    std::vector<SymbolTable *> tables;
};

#endif //HW4_UESER_FURINA_SYMBOL_HPP
