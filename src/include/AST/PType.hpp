#ifndef AST_P_TYPE_H
#define AST_P_TYPE_H

#include <memory>
#include <string>
#include <vector>
#include <algorithm>

class PType;

using PTypeSharedPtr = std::shared_ptr<PType>;

class PType {
  public:
    enum class PrimitiveTypeEnum : uint8_t {
        kVoidType,
        kIntegerType,
        kRealType,
        kBoolType,
        kStringType
    };

  private:
    PrimitiveTypeEnum m_type;
    std::vector<uint64_t> m_dimensions;
    mutable std::string m_type_string;
    mutable bool m_type_string_is_valid = false;

  public:
    ~PType() = default;
    
    PType(const PrimitiveTypeEnum type = PrimitiveTypeEnum::kVoidType) : m_type(type) {}
    int getDimension(){
      return m_dimensions.size();
    }
    void setDimensions(std::vector<uint64_t> &p_dims) {
        m_dimensions = std::move(p_dims);
    }
    void setDime(int n){
      std::reverse(m_dimensions.begin(),m_dimensions.end());
      auto s=m_dimensions.size();
      for(int i=0;i<s-n;i++){
        m_dimensions.pop_back();
      }
      std::reverse(m_dimensions.begin(),m_dimensions.end());
      m_type_string_is_valid = false;
    }
    PrimitiveTypeEnum getPrimitiveType() const { return m_type; }
    const char *getPTypeCString() const;
};

#endif
