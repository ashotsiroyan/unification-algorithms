#pragma once

#include <vector>

struct Term;
using TermPtr = std::shared_ptr<const Term>;

// A first-order term, using the textbook naming convention:
//   - names starting with u-z are variables:            x, y1, z'
//   - names starting with a-e, and numbers, are constants: a, b2, 0
//   - all other names are function or predicate symbols: f(x), P(x, a)
// Only functions have arguments, and a function always has at least one.
// Predicates are treated as function symbols, since they unify the same way.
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

// A set of terms that must all become equal. An equation s = t is the set {s, t}.
using TermSet = std::vector<TermPtr>;

// Shared input for all unification algorithms: every set must be unified,
// all with the same substitution. Each set has at least two terms.
struct UnificationProblem {
    std::vector<TermSet> sets;
};

class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Parsing. Syntax:
//   term     := variable | constant | name '(' term (',' term)* ')'
//   equation := term '=' term
//   set      := '{' term ',' term (',' term)* '}'
//   problem  := (equation | set) ((';' | newline) (equation | set))*
// An equation s = t is stored as the set {s, t}.
// Each function symbol must be used with a single arity throughout the input.
// All functions throw ParseError on malformed input.
TermPtr parseTerm(const std::string& text);
UnificationProblem parseProblem(const std::string& text);

std::string toString(const TermPtr& term);
std::string toString(const TermSet& set);   // {t1, t2, ..., tn}
