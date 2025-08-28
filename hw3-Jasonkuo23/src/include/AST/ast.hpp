#ifndef AST_AST_NODE_H
#define AST_AST_NODE_H

#include <cstdint>
#include "visitor/AstNodeVisitor.hpp"

class AstNodeVisitor;

struct Location {
    uint32_t line;
    uint32_t col;

    ~Location() = default;
    Location(const uint32_t line, const uint32_t col) : line(line), col(col) {}
};

struct Const_value {
	int int_v;
	float float_v;
	bool bool_v;
	char *string_v;
	bool is_int = false;
	bool is_float = false;
	bool is_bool = false;
	bool is_string = false;
};

struct Binary_op {
    bool is_and = false;
    bool is_or = false;
    bool is_not = false;
    bool is_lt = false;
    bool is_le = false;
    bool is_gt = false;
    bool is_ge = false;
    bool is_ne = false;
    bool is_eq = false;
    bool is_plus = false;
    bool is_minus = false;
    bool is_mul = false;
    bool is_div = false;
    bool is_mod = false;
};

struct Unary_op {
    bool is_negate = false;
    bool is_not = false;
};

class AstNode {
  protected:
    Location location;

  public:
    virtual ~AstNode() = 0;
    AstNode(const uint32_t line, const uint32_t col);

    // Delete copy/move operations to avoid slicing. [1]
    // And "You almost never want to copy or move polymorphic objects. They
    // generally live on the heap, and are accessed via (smart) pointers." [2]
    // [1]
    // https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-copy-virtual
    // [2] https://stackoverflow.com/a/54792149

    AstNode(const AstNode &) = delete;
    AstNode(AstNode &&) = delete;
    AstNode &operator=(const AstNode &) = delete;
    AstNode &operator=(AstNode &&) = delete;

    const Location &getLocation() const;

    virtual void print() = 0;
    virtual void accept(AstNodeVisitor &p_visitor) = 0;
};

#endif
