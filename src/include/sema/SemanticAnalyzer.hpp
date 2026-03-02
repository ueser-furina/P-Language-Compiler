#ifndef SEMA_SEMANTIC_ANALYZER_H
#define SEMA_SEMANTIC_ANALYZER_H

#include "sema/ErrorPrinter.hpp"
#include "visitor/AstNodeVisitor.hpp"
#include "Symbol.hpp"
#include <set>

class SemanticAnalyzer final : public AstNodeVisitor {
  private:
    struct TAL
    {
      Location sLoc = {1,1};
      PType sType;
      bool sValid = true;
      std::string name;
      int val=0;
      TAL( Location loc ,PType type) :sLoc(loc.line,loc.col) ,sType(type){}
      TAL( Location loc ,PType type ,int n) :sLoc(loc.line,loc.col) ,sType(type), val(n){}
      TAL( Location loc ,PType type,std::string s) :sLoc(loc.line,loc.col) ,sType(type),name(s){}
      TAL(bool b):sValid(b){}
    };
    
    ErrorPrinter m_error_printer{stderr};
    SymbolManager m_symbol_manager;
    int m_cntpara=0;
    std::vector<std::string> m_forbiden;//usually loop
    std::stack<std::string> m_scope;
    bool doDump = true;
  
    std::set<std::string> skip_sementic; 
    std::unordered_map<std::string,std::stack<SymbolEntry>> m_context_maneger;

    std::stack<TAL*> m_stackOfExpression;
    std::vector<std::string> m_operator;
    std::vector<Location> m_u_op_location;
    std::stack<PType> m_function_scope;


    bool m_varRefErrorOcuurInChild =false;
    bool m_unOPErrorOcuurInChild =false;


    // TODO: something like symbol manager (manage symbol tables)
    //       context manager, return type manager
  public:
    void dumpSymbol(SymbolTable *ST);

    ~SemanticAnalyzer() = default;
    SemanticAnalyzer() = default;
    bool isError(){
      return m_error_printer.isErrorExist();
    }
    bool setDumpFalse(){
      doDump = false;
    }
    PType* strToPtype(std::string s){
      PType* pp;
      std::string s1;
      std::vector<uint64_t> dim; 
      if(s.find(' ')!= std::string::npos){
        std::string s2;
        s1 = s.substr(0,s.find(' '));
        s2 = s.substr(s.find(' ')+2);
        while(s2.find(']')!= std::string::npos){
          dim.emplace_back(stoi(s2.substr( 0 , s2.find(']'))));
          s2 = s2.substr(s2.find(']')+1);
        }
      }else{
        s1 = s;
      }
      //printf("daddddddddddddddddddddddddddddddddddddddddddds1 = %s\n",s1.c_str());
      if(s1 == "integer") pp = new PType(PType::PrimitiveTypeEnum::kIntegerType);
      else if(s1 == "boolean") pp = new PType(PType::PrimitiveTypeEnum::kBoolType);
      else if(s1 == "real") pp = new PType(PType::PrimitiveTypeEnum::kRealType);
      else if(s1 == "string") pp = new PType(PType::PrimitiveTypeEnum::kStringType);
      else  pp = new PType(PType::PrimitiveTypeEnum::kVoidType);
      pp->setDimensions(dim);
      return pp;
    }

    void visit(ProgramNode &p_program) override;
    void visit(DeclNode &p_decl) override;
    void visit(VariableNode &p_variable) override;
    void visit(ConstantValueNode &p_constant_value) override;
    void visit(FunctionNode &p_function) override;
    void visit(CompoundStatementNode &p_compound_statement) override;
    void visit(PrintNode &p_print) override;
    void visit(BinaryOperatorNode &p_bin_op) override;
    void visit(UnaryOperatorNode &p_un_op) override;
    void visit(FunctionInvocationNode &p_func_invocation) override;
    void visit(VariableReferenceNode &p_variable_ref) override;
    void visit(AssignmentNode &p_assignment) override;
    void visit(ReadNode &p_read) override;
    void visit(IfNode &p_if) override;
    void visit(WhileNode &p_while) override;
    void visit(ForNode &p_for) override;
    void visit(ReturnNode &p_return) override;
};

#endif
