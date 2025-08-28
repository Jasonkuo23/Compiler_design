#ifndef AST_P_TYPE_H
#define AST_P_TYPE_H

#include <memory>
#include <string>
#include <vector>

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
    PType(const PrimitiveTypeEnum type) : m_type(type) { m_dimensions.clear(); }

    void setDimensions(std::vector<uint64_t> &p_dims) {
        m_dimensions = std::move(p_dims);
    }
    void clearDimensions() { m_dimensions.clear(); }

    PrimitiveTypeEnum getPrimitiveType() const { return m_type; }
    const char *getPTypeCString() const;
    const uint8_t get_dimensions() const { return static_cast<uint8_t>(m_dimensions.size()); }
    std::vector<uint64_t> getDVector() const { return m_dimensions; }

    bool isInteger() { return m_type == PrimitiveTypeEnum::kIntegerType; }
    bool isReal() { return m_type == PrimitiveTypeEnum::kRealType; }
    bool isBool() { return m_type == PrimitiveTypeEnum::kBoolType; }
    bool isVoid() { return m_type == PrimitiveTypeEnum::kVoidType; }
    bool isString() { return m_type == PrimitiveTypeEnum::kStringType; }
    bool isArray() { return m_dimensions.size() > 0; }
};

#endif
