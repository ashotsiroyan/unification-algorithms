#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

struct Term;
using TermPtr = std::shared_ptr<const Term>;

// uppercase letter or '_' are variables; other names are constants when
// written without arguments and functions when written with them.
// Only functions have arguments, and a function always has at least one.
struct Term {
    enum class Kind { Variable, Constant, Function };

    Kind kind;
    std::string name;
    std::vector<TermPtr> args;

    bool isVariable() const { return kind == Kind::Variable; }
    bool isConstant() const { return kind == Kind::Constant; }
    bool isFunction() const { return kind == Kind::Function; }
    std::size_t arity() const { return args.size(); }

    static TermPtr variable(std::string name);
    static TermPtr constant(std::string name);
    static TermPtr function(std::string name, std::vector<TermPtr> args);
};

struct Equation {
    TermPtr lhs;
    TermPtr rhs;
};

struct UnificationProblem {
    std::vector<Equation> equations;
};

class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Parsing. Syntax:
//   term     := Variable | name | name '(' term (',' term)* ')'
//   equation := term '=' term
//   problem  := equation ((';' | newline) equation)*
// Each symbol must be used with a single arity throughout the input, so the
// same name cannot be both a constant and a function.
// All functions throw ParseError on malformed input.
TermPtr parseTerm(const std::string& text);
Equation parseEquation(const std::string& text);
UnificationProblem parseProblem(const std::string& text);

std::string toString(const TermPtr& term);
std::string toString(const Equation& equation);
