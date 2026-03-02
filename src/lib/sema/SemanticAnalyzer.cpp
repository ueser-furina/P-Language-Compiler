#include "sema/Error.hpp"
#include "sema/SemanticAnalyzer.hpp"
#include "visitor/AstNodeInclude.hpp"
#include "sema/Symbol.hpp"
#include <cstring>
#define PPT PType::PrimitiveTypeEnum 

void dumpDemarcation(const char chr) {
    for (size_t i = 0; i < 110; ++i) {
        printf("%c", chr);
    }
    puts("");
}

void SemanticAnalyzer::dumpSymbol(SymbolTable *ST) {
    if(!doDump)return;
    dumpDemarcation('=');
    printf("%-33s%-11s%-11s%-17s%-11s\n", "Name", "Kind", "Level", "Type","Attribute");
    dumpDemarcation('-');
    for(auto &item : *ST->getEntries()){
        printf("%-33s",item.getVariableName().c_str());
        printf("%-11s", item.getKind().c_str());
        printf("%d%-10s", item.getLevel(), item.getLevel()==0 ? "(global)" :"(local)");
        printf("%-17s", item.getType().get()->getPTypeCString());
        printf("%-11s", item.getAttribute().c_str());
        puts("");
    }
    dumpDemarcation('-');
}

void SemanticAnalyzer::visit(ProgramNode &p_program) {
    auto* ST = new SymbolTable;
    m_scope.push("program");
    ST->addSymbol(p_program.getNameCString(),"program",0,PTypeSharedPtr(new PType(PPT::kVoidType)),"");
    m_symbol_manager.pushScope(ST);
    p_program.visitChildNodes(*this);
    //TODO
    dumpSymbol(m_symbol_manager.getSymbolTable());
    m_symbol_manager.popScope();
    m_scope.pop();
}

void SemanticAnalyzer::visit(DeclNode &p_decl) {
    p_decl.visitChildNodes(*this);
}

//Name
//Type
//Constant value
void SemanticAnalyzer::visit(VariableNode &p_variable) {
    auto* ST = m_symbol_manager.getSymbolTable();
    
    //for_loop_redclare check
    for(auto item:m_forbiden){
        if(item==p_variable.getNameCString()) {
            if(m_scope.top()=="for"){
                m_forbiden.emplace_back("");
            }
            m_error_printer.print(SymbolRedeclarationError(p_variable.getLocation(),p_variable.getNameCString()));
            return;
        }
    }
    auto symbol = m_symbol_manager.currentLevelNameUsed(p_variable.getNameCString());
    if(symbol != nullptr){
        m_error_printer.print(SymbolRedeclarationError(p_variable.getLocation(),p_variable.getNameCString()));
        return;
    }
    //add function's parameter
    if(m_scope.top()=="function") {
        ST->addSymbol(p_variable.getNameCString(),"parameter",m_symbol_manager.getLevel(),p_variable.getTypeSharedPtr(),"");
        m_cntpara--;
    }
    //for_loop variable declaration
    else if(m_scope.top()=="for"){
        m_forbiden.emplace_back(p_variable.getNameCString());
        ST->alterSymbolBack()->alterVariableName(p_variable.getNameCString());
        ST->alterSymbolBack()->alterType(p_variable.getTypeSharedPtr());
    }
    //add variable
    else{
        ST->addSymbol(p_variable.getNameCString(),"variable",m_symbol_manager.getLevel(),p_variable.getTypeSharedPtr(),"");
    }
    // arr variable declare error
    std::string scaler = p_variable.getTypeCString();
    for(int i=scaler.find(' ');i<scaler.size()-1;i++){
        if(scaler[i-1]=='[' && scaler[i]-'0' < 1 && scaler[i+1]==']'){
            m_error_printer.print(NonPositiveArrayDimensionError(p_variable.getLocation(),p_variable.getNameCString()));
            m_symbol_manager.allLevelNameUsed(p_variable.getNameCString())->setSementicTrue();
            break;
        }
    }
    m_scope.emplace("variable");
    p_variable.visitChildNodes(*this);
    m_scope.pop();
}

void SemanticAnalyzer::visit(ConstantValueNode &p_constant_value) {
    if(p_constant_value.getTypeSharedPtr().get()->getPrimitiveType()==PPT::kIntegerType){
        m_stackOfExpression.emplace(new TAL(p_constant_value.getLocation(),*p_constant_value.getTypeSharedPtr(),std::stoi(p_constant_value.getConstantValueCString())));
    }
    else m_stackOfExpression.emplace(new TAL(p_constant_value.getLocation(),*p_constant_value.getTypeSharedPtr()));

    if(m_scope.top() != "variable")return;
    auto* ST = m_symbol_manager.getSymbolTable();
    ST->alterSymbolBack()->alterAttribute(p_constant_value.getConstantValueCString());
    ST->alterSymbolBack()->alterKind("constant");
}

void SemanticAnalyzer::visit(FunctionNode &p_function) {
    std::string s = p_function.getPrototypeCString();
    std::string s1 = s.substr(0,s.find(' '));
    std::string s2 = s.substr(s.find(' ')+2);
    s2 = s2.substr(0,s2.size()-1);
    auto symbol = m_symbol_manager.currentLevelNameUsed(p_function.getNameCString());
    
    if(symbol == nullptr){
        m_symbol_manager.getSymbolTable()->addSymbol(p_function.getNameCString(),"function",m_symbol_manager.getLevel(),PTypeSharedPtr(p_function.getSharedPtr()->get()),s2);
        m_function_scope.emplace(PType(*p_function.getSharedPtr()->get()));
    }
    else{
        m_error_printer.print(SymbolRedeclarationError(p_function.getLocation(),p_function.getNameCString()));
        m_function_scope.emplace(PType(PPT::kVoidType));
    }

    auto* ST = new SymbolTable;
    m_symbol_manager.pushScope(ST);
    m_scope.push("function");
    p_function.visitChildNodes(*this);

    m_function_scope.pop();
    m_scope.pop();
}

void SemanticAnalyzer::visit(CompoundStatementNode &p_compound_statement) {
    if(m_scope.top()!="function"){
        auto* ST = new SymbolTable;
        m_symbol_manager.pushScope(ST);
    }
    m_scope.push("comp");
    p_compound_statement.visitChildNodes(*this);

    dumpSymbol(m_symbol_manager.getSymbolTable());
    m_symbol_manager.popScope();
    m_scope.pop();
}

void SemanticAnalyzer::visit(PrintNode &p_print) {
    p_print.visitChildNodes(*this);
    auto operend = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(!operend->sValid){
        return;
    }
    if(operend->sType.getDimension() != 0 || operend->sType.getPrimitiveType()==PPT::kVoidType){
        m_error_printer.print(PrintOutNonScalarTypeError(operend->sLoc));
    }
}

void SemanticAnalyzer::visit(BinaryOperatorNode &p_bin_op) {
    p_bin_op.visitChildNodes(*this);
    auto operend2 = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    auto operend1 = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if( !operend1->sValid  || !operend2->sValid){
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    if(strcmp(p_bin_op.getOpCString(),"+")==0 || strcmp(p_bin_op.getOpCString(),"-")==0 || strcmp(p_bin_op.getOpCString(),"*")==0 || strcmp(p_bin_op.getOpCString(),"/")==0 ){
        if(operend1->sType.getDimension()!=operend2->sType.getDimension()){
            switch (p_bin_op.getOpCString()[0])
            {
            case '+':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kPlusOp,&operend1->sType,&operend2->sType));break;
            case '-':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kMinusOp,&operend1->sType,&operend2->sType));break;
            case '*':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kMultiplyOp,&operend1->sType,&operend2->sType));break;
            case '/':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kDivideOp,&operend1->sType,&operend2->sType));break;
            }
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        if( operend1->sType.getPrimitiveType() == PPT::kIntegerType&& operend2->sType.getPrimitiveType() == PPT::kIntegerType){
            m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),operend1->sType));
        }
        else if(operend1->sType.getPrimitiveType() == PPT::kRealType && (operend2->sType.getPrimitiveType() == PPT::kIntegerType || operend2->sType.getPrimitiveType() == PPT::kRealType)){
            m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),operend1->sType));
        }
        else if(operend2->sType.getPrimitiveType() == PPT::kRealType && (operend1->sType.getPrimitiveType() == PPT::kIntegerType || operend1->sType.getPrimitiveType() == PPT::kRealType)){
            m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),operend2->sType));
        }        
        else if( strcmp(p_bin_op.getOpCString(),"+")==0  && (operend1->sType.getPrimitiveType() == PPT::kStringType && operend2->sType.getPrimitiveType() == PPT::kStringType)){
            m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),operend2->sType));
        }else{
            switch (p_bin_op.getOpCString()[0])
            {
            case '+':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kPlusOp,&operend1->sType,&operend2->sType));break;
            case '-':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kMinusOp,&operend1->sType,&operend2->sType));break;
            case '*':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kMultiplyOp,&operend1->sType,&operend2->sType));break;
            case '/':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kDivideOp,&operend1->sType,&operend2->sType));break;
            }
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
    }
    if(strcmp(p_bin_op.getOpCString(),"mod")==0){
        if(operend1->sType.getPrimitiveType() != PPT::kIntegerType || operend2->sType.getPrimitiveType() != PPT::kIntegerType ||(operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kModOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),operend1->sType));
    }
    if(strcmp(p_bin_op.getOpCString(),"and")==0 || strcmp(p_bin_op.getOpCString(),"or")==0 || strcmp(p_bin_op.getOpCString(),"not")==0){
        if(operend1->sType.getPrimitiveType() != PPT::kBoolType || operend2->sType.getPrimitiveType() != PPT::kBoolType || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            switch (p_bin_op.getOpCString()[0])
            {
            case 'a':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kAndOp,&operend1->sType,&operend2->sType));break;
            case 'o':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kOrOp,&operend1->sType,&operend2->sType));break;
            case 'n':  m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kNotOp,&operend1->sType,&operend2->sType));break;
            }
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),operend1->sType));
    }
    if(strcmp(p_bin_op.getOpCString(),"<")==0){
        if( (operend1->sType.getPrimitiveType() != PPT::kIntegerType && operend1->sType.getPrimitiveType() != PPT::kRealType)
        || (operend2->sType.getPrimitiveType() != PPT::kIntegerType && operend2->sType.getPrimitiveType() != PPT::kRealType) 
        || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kLessOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),PType(PPT::kBoolType)));
    }
    if(strcmp(p_bin_op.getOpCString(),">")==0){
        if( (operend1->sType.getPrimitiveType() != PPT::kIntegerType && operend1->sType.getPrimitiveType() != PPT::kRealType)
        || (operend2->sType.getPrimitiveType() != PPT::kIntegerType && operend2->sType.getPrimitiveType() != PPT::kRealType) 
        || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kGreaterOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),PType(PPT::kBoolType)));
    }
    if(strcmp(p_bin_op.getOpCString(),"<=")==0){
        if( (operend1->sType.getPrimitiveType() != PPT::kIntegerType && operend1->sType.getPrimitiveType() != PPT::kRealType)
        || (operend2->sType.getPrimitiveType() != PPT::kIntegerType && operend2->sType.getPrimitiveType() != PPT::kRealType) 
        || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kLessOrEqualOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),PType(PPT::kBoolType)));
    }
    if(strcmp(p_bin_op.getOpCString(),">=")==0){
        if( (operend1->sType.getPrimitiveType() != PPT::kIntegerType && operend1->sType.getPrimitiveType() != PPT::kRealType)
        || (operend2->sType.getPrimitiveType() != PPT::kIntegerType && operend2->sType.getPrimitiveType() != PPT::kRealType) 
        || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kGreaterOrEqualOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),PType(PPT::kBoolType)));
    }
    if(strcmp(p_bin_op.getOpCString(),"=")==0){
        if( (operend1->sType.getPrimitiveType() != PPT::kIntegerType && operend1->sType.getPrimitiveType() != PPT::kRealType)
        || (operend2->sType.getPrimitiveType() != PPT::kIntegerType && operend2->sType.getPrimitiveType() != PPT::kRealType) 
        || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kEqualOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),PType(PPT::kBoolType)));
    }
    if(strcmp(p_bin_op.getOpCString(),"<>")==0){
        if( (operend1->sType.getPrimitiveType() != PPT::kIntegerType && operend1->sType.getPrimitiveType() != PPT::kRealType)
        || (operend2->sType.getPrimitiveType() != PPT::kIntegerType && operend2->sType.getPrimitiveType() != PPT::kRealType) 
        || (operend1->sType.getDimension()!=0  || operend2->sType.getDimension()!= 0 )){
            m_error_printer.print(InvalidBinaryOperandError(p_bin_op.getLocation(),Operator::kNotEqualOp,&operend1->sType,&operend2->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_bin_op.getLocation(),PType(PPT::kBoolType)));
    }
}

void SemanticAnalyzer::visit(UnaryOperatorNode &p_un_op) {
    p_un_op.visitChildNodes(*this);
    auto operend = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(!operend->sValid){
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    if(strcmp(p_un_op.getOpCString(),"neg")==0){
        if(operend->sType.getPrimitiveType()!= PPT::kRealType && operend->sType.getPrimitiveType()!= PPT::kIntegerType){
            m_error_printer.print(InvalidUnaryOperandError(p_un_op.getLocation(),Operator::kNegOp,&operend->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_un_op.getLocation(),operend->sType));
    }
    if(strcmp(p_un_op.getOpCString(),"not")==0){
        if(operend->sType.getPrimitiveType()!= PPT::kBoolType ||operend->sType.getDimension()!=0){
            m_error_printer.print(InvalidUnaryOperandError(p_un_op.getLocation(),Operator::kNotOp,&operend->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
        m_stackOfExpression.emplace(new TAL(p_un_op.getLocation(),operend->sType));
    }
}

void SemanticAnalyzer::visit(FunctionInvocationNode &p_func_invocation) {
    auto symbol = m_symbol_manager.allLevelNameUsed(p_func_invocation.getNameCString());
    if(symbol == nullptr){
        m_error_printer.print(UndeclaredSymbolError(p_func_invocation.getLocation(),p_func_invocation.getNameCString()));
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    if( symbol->getKind() != "function"){
        m_error_printer.print(NonFunctionSymbolError(p_func_invocation.getLocation(),p_func_invocation.getNameCString()));
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    std::vector<PType*> temp; 
    std::string s = symbol->getAttribute();
    while(s.find(',')!= std::string::npos){
        //printf("%s\n",s.c_str());
        temp.emplace_back(strToPtype(s.substr(0,s.find(','))));
        s =s.substr(s.find(',')+2);
    }
    if(s!="") temp.emplace_back(strToPtype(s));
    if(temp.size() != p_func_invocation.getIndices()){
        m_error_printer.print(ArgumentNumberMismatchError(p_func_invocation.getLocation(),p_func_invocation.getNameCString()));
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    m_scope.emplace("func_invocation");
    p_func_invocation.visitChildNodes(*this);
    m_scope.pop();

    std::vector<TAL*> tempTAl;
    bool childError = false;
    for(int i=0;i<p_func_invocation.getIndices();i++){
        TAL* topExpPtr = m_stackOfExpression.top();
        if(!topExpPtr->sValid){
            childError = true;
        }
        tempTAl.emplace_back(topExpPtr);
        m_stackOfExpression.pop();
    }
    if(childError){
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    for(int i=tempTAl.size()-1,j=0;i>=0;i--,j++){
        if( strcmp(tempTAl[i]->sType.getPTypeCString(),temp[j]->getPTypeCString())!= 0 
        && !( (tempTAl[i]->sType.getPrimitiveType() == PPT::kIntegerType && tempTAl[i]->sType.getDimension()==0) && (temp[j]->getPrimitiveType()== PPT::kRealType&& temp[j]->getDimension()==0))){
            m_error_printer.print(IncompatibleArgumentTypeError(tempTAl[i]->sLoc,temp[j],&tempTAl[i]->sType));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
    }
    m_stackOfExpression.emplace(new TAL(p_func_invocation.getLocation(),*symbol->getType()));
}
//Name
//Indices
//A list of expression nodes
void SemanticAnalyzer::visit(VariableReferenceNode &p_variable_ref) {
    auto symbol = m_symbol_manager.allLevelNameUsed(p_variable_ref.getNameCString());
    //1.The identifier has to be in symbol tables.
    if(symbol == nullptr){
        m_error_printer.print(UndeclaredSymbolError(p_variable_ref.getLocation(),p_variable_ref.getNameCString()));
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    //(Skip the rest of semantic checks if there are any errors in the node of the declaration of the referred symbol)
    if(symbol->skipSementic()){
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }

    //2.The kind of symbol has to be a parameter, variable, loop_var, or constant.
    if(symbol->getKind() == "function" || symbol->getKind() == "program"){
        if(!symbol->skipSementic()) m_error_printer.print(NonVariableSymbolError(p_variable_ref.getLocation(),p_variable_ref.getNameCString()));
        symbol->setSementicTrue();
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }

    m_scope.push("var_ref");
    p_variable_ref.visitChildNodes(*this);
    m_scope.pop();

    if(!symbol->skipSementic()){
        std::string type = symbol->getType().get()->getPTypeCString();
        int cnt = 0;
        for(int i=0;i<type.size();i++){
            if(type[i]=='[')cnt++;
        }
    std::vector<TAL*> tempTAl;
    bool childError = false;
    for(int i=0;i<p_variable_ref.getIndices();i++){
        TAL* topExpPtr = m_stackOfExpression.top();
        if(!topExpPtr->sValid){
            childError = true;
        }
        tempTAl.emplace_back(topExpPtr);
        m_stackOfExpression.pop();
    }
    if(childError){
        m_stackOfExpression.emplace(new TAL(false));
        return;
    }
    //3.Each index of an array reference must be of the integer type.
    for(int i=tempTAl.size()-1;i>=0;i--){
        if(tempTAl[i]->sType.getPrimitiveType() != PPT::kIntegerType){
            m_error_printer.print(NonIntegerArrayIndexError(tempTAl[i]->sLoc));
            m_stackOfExpression.emplace(new TAL(false));
            return;
        }
    }
    if(p_variable_ref.getIndices()<=cnt){
        auto  curtype = *symbol->getType();
        curtype.setDime(cnt-p_variable_ref.getIndices());
        m_stackOfExpression.emplace(new TAL(p_variable_ref.getLocation(),curtype,p_variable_ref.getNameCString()));
    }
    //4.An over array subscript is forbidden
    if(p_variable_ref.getIndices()>cnt){
        m_error_printer.print(OverArraySubscriptError(p_variable_ref.getLocation(),p_variable_ref.getNameCString()));
        m_stackOfExpression.emplace(new TAL(false));
        }
    }
}

//Location
//Line and column numbers of ':='
//Lvalue
//A variable reference node
//Expression
//An expression node:
void SemanticAnalyzer::visit(AssignmentNode &p_assignment) {
    p_assignment.visitChildNodes(*this);

    auto expr = m_stackOfExpression.top();
    m_stackOfExpression.pop();

    auto varRef = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(!varRef->sValid){
        return;
    }
    if(varRef->sType.getDimension() != 0 ){
        m_error_printer.print(AssignWithArrayTypeError(varRef->sLoc));
        return;
    }
    auto symbol = m_symbol_manager.allLevelNameUsed(varRef->name);
    if(symbol==nullptr)return;
    if(symbol->getKind() == "constant"){
        m_error_printer.print(AssignToConstantError(varRef->sLoc,symbol->getVariableName()));
        return;    
    }
    if(symbol->getKind() == "loop_var" && m_scope.top()!="for"){
        m_error_printer.print(AssignToLoopVarError(varRef->sLoc));
        return;    
    }

    if(!expr->sValid){
        return;
    }

    if(expr->sType.getDimension() != 0 ){
        m_error_printer.print(AssignWithArrayTypeError(expr->sLoc));
        return;
    }
    if(varRef->sType.getPrimitiveType() != expr->sType.getPrimitiveType() || varRef->sType.getDimension() != expr->sType.getDimension()){
        if(varRef->sType.getPrimitiveType() == PPT::kRealType && expr->sType.getPrimitiveType()==PPT::kIntegerType 
        &&( varRef->sType.getDimension()==0 && expr->sType.getDimension()==0)){
            m_stackOfExpression.emplace(expr);
            return;
        }
        m_error_printer.print(IncompatibleAssignmentError(p_assignment.getLocation(),&varRef->sType,&expr->sType));
        return;
    }
    m_stackOfExpression.emplace(expr);
}

void SemanticAnalyzer::visit(ReadNode &p_read) {
    p_read.visitChildNodes(*this);

    auto operend = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(!operend->sValid){
        return;
    }
    if(operend->sType.getDimension() != 0){
        m_error_printer.print(ReadToNonScalarTypeError(operend->sLoc));
        return;
    }
    auto symbol = m_symbol_manager.allLevelNameUsed(operend->name);
    if(symbol!= nullptr && (symbol->getKind() == "loop_var" || symbol->getKind()=="constant")){
        m_error_printer.print(ReadToConstantOrLoopVarError(operend->sLoc));
    }
}

void SemanticAnalyzer::visit(IfNode &p_if) {
    p_if.visitChildNodes(*this);

    auto cond = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(!cond->sValid){
        return;
    }
    if(cond->sType.getPrimitiveType() != PPT::kBoolType){
        m_error_printer.print(NonBooleanConditionError(cond->sLoc));
        return;
    }
}

void SemanticAnalyzer::visit(WhileNode &p_while) {
    p_while.visitChildNodes(*this);
    auto cond = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(!cond->sValid){
        return;
    }
    if(cond->sType.getPrimitiveType() != PPT::kBoolType){
        m_error_printer.print(NonBooleanConditionError(cond->sLoc));
        return;
    }
}

void SemanticAnalyzer::visit(ForNode &p_for) {
    auto* ST = new SymbolTable;
    m_symbol_manager.pushScope(ST);
    ST->addSymbol("","loop_var",m_symbol_manager.getLevel(),nullptr,"");
    m_scope.push("for");
    p_for.visitChildNodes(*this);
    m_scope.pop();

    if(m_forbiden.back()==""){
        m_symbol_manager.getSymbolTable()->getEntries()->clear();
    }
    dumpSymbol(m_symbol_manager.getSymbolTable());
    m_symbol_manager.popScope();
    m_forbiden.pop_back();

    auto upper = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(m_stackOfExpression.empty()){
        return;
    }
    auto lower = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(upper->val <= lower->val){
        m_error_printer.print(NonIncrementalLoopVariableError(p_for.getLocation()));
    }
}

void SemanticAnalyzer::visit(ReturnNode &p_return) {
    m_scope.emplace("return");
    p_return.visitChildNodes(*this);
    m_scope.pop();

    auto returval  = m_stackOfExpression.top();
    m_stackOfExpression.pop();
    if(m_function_scope.empty() || m_function_scope.top().getPrimitiveType() == PPT::kVoidType){
        m_error_printer.print(ReturnFromVoidError(p_return.getLocation()));
        return;
    }
    if(!returval->sValid){
        return;
    }
    if(returval->sType.getDimension() !=  m_function_scope.top().getDimension()){
        m_error_printer.print(IncompatibleReturnTypeError(returval->sLoc,&m_function_scope.top(),&returval->sType));
        return;
    }
    if(returval->sType.getPrimitiveType() !=  m_function_scope.top().getPrimitiveType()){
        if(returval->sType.getPrimitiveType()==PPT::kIntegerType && m_function_scope.top().getPrimitiveType()==PPT::kRealType 
        && returval->sType.getDimension()==0 &&  m_function_scope.top().getDimension() ==0){
            return;
        }
        m_error_printer.print(IncompatibleReturnTypeError(returval->sLoc,&m_function_scope.top(),&returval->sType));
        return;
    }
}
