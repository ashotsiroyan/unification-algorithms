#include "term.h"

#include <cassert>
#include <cctype>
#include <map>

TermPtr Term::variable(std::string name) {
    return std::make_shared<const Term>(Term{Kind::Variable, std::move(name), {}});
}

TermPtr Term::constant(std::string name) {
    return std::make_shared<const Term>(Term{Kind::Constant, std::move(name), {}});
}

TermPtr Term::function(std::string name, std::vector<TermPtr> args) {
    assert(!args.empty() && "functions need at least one argument; use Term::constant");
    return std::make_shared<const Term>(Term{Kind::Function, std::move(name), std::move(args)});
}

namespace {

class Parser {
public:
    explicit Parser(const std::string& text) : text(text) {}

    UnificationProblem parseProblem() {
        UnificationProblem problem;
        while (true) {
            skipSeparators();
            if (atEnd()) {
                break;
            }
            problem.equations.push_back(parseEquation());
            skipSpaces();
            if (!atEnd() && !isSeparator(text[pos])) {
                fail("expected ';' or newline between equations");
            }
        }
        if (problem.equations.empty()) {
            fail("no equations given");
        }
        return problem;
    }

    Equation parseEquation() {
        TermPtr lhs = parseTerm();
        expect('=');
        TermPtr rhs = parseTerm();
        return {lhs, rhs};
    }

    TermPtr parseTerm() {
        skipSpaces();
        std::size_t start = pos;
        std::string name = parseIdentifier();

        if (std::isupper(static_cast<unsigned char>(name[0])) || name[0] == '_') {
            skipSpaces();
            if (peekIs('(')) {
                fail("variable '" + name + "' cannot have arguments");
            }
            return Term::variable(std::move(name));
        }

        if (!consume('(')) {
            checkArity(name, 0, start);
            return Term::constant(std::move(name));
        }

        std::vector<TermPtr> args;
        do {
            args.push_back(parseTerm());
        } while (consume(','));
        expect(')');
        checkArity(name, args.size(), start);
        return Term::function(std::move(name), std::move(args));
    }

    void expectEnd() {
        skipSpaces();
        if (!atEnd()) {
            fail(std::string("unexpected '") + text[pos] + "'");
        }
    }

private:
    const std::string& text;
    std::size_t pos = 0;
    std::map<std::string, std::size_t> arities;

    bool atEnd() const { return pos >= text.size(); }

    static bool isSeparator(char c) { return c == ';' || c == '\n'; }

    static bool isIdentifierChar(char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
    }

    void skipSpaces() {
        while (!atEnd() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r')) {
            ++pos;
        }
    }

    void skipSeparators() {
        while (!atEnd() && (isSeparator(text[pos]) || std::isspace(static_cast<unsigned char>(text[pos])))) {
            ++pos;
        }
    }

    bool peekIs(char c) const { return !atEnd() && text[pos] == c; }

    bool consume(char c) {
        skipSpaces();
        if (peekIs(c)) {
            ++pos;
            return true;
        }
        return false;
    }

    void expect(char c) {
        if (!consume(c)) {
            fail(std::string("expected '") + c + "'");
        }
    }

    std::string parseIdentifier() {
        std::size_t start = pos;
        while (!atEnd() && isIdentifierChar(text[pos])) {
            ++pos;
        }
        if (start == pos) {
            fail(atEnd() ? "unexpected end of input, expected a term" : "expected a term");
        }
        return text.substr(start, pos - start);
    }

    void checkArity(const std::string& name, std::size_t arity, std::size_t at) {
        auto [it, inserted] = arities.emplace(name, arity);
        if (!inserted && it->second != arity) {
            fail("symbol '" + name + "' used with " + std::to_string(arity) +
                 " argument(s), but with " + std::to_string(it->second) + " elsewhere", at);
        }
    }

    [[noreturn]] void fail(const std::string& message) const { fail(message, pos); }

    // Reports the error with a 1-based line and column.
    [[noreturn]] void fail(const std::string& message, std::size_t at) const {
        std::size_t line = 1;
        std::size_t column = 1;
        for (std::size_t i = 0; i < at && i < text.size(); ++i) {
            if (text[i] == '\n') {
                ++line;
                column = 1;
            } else {
                ++column;
            }
        }
        throw ParseError("line " + std::to_string(line) + ", column " + std::to_string(column) + ": " + message);
    }
};

} // namespace

TermPtr parseTerm(const std::string& text) {
    Parser parser(text);
    TermPtr term = parser.parseTerm();
    parser.expectEnd();
    return term;
}

Equation parseEquation(const std::string& text) {
    Parser parser(text);
    Equation equation = parser.parseEquation();
    parser.expectEnd();
    return equation;
}

UnificationProblem parseProblem(const std::string& text) {
    return Parser(text).parseProblem();
}

std::string toString(const TermPtr& term) {
    std::string result = term->name;
    if (!term->args.empty()) {
        result += '(';
        for (std::size_t i = 0; i < term->args.size(); ++i) {
            if (i > 0) {
                result += ", ";
            }
            result += toString(term->args[i]);
        }
        result += ')';
    }
    return result;
}

std::string toString(const Equation& equation) {
    return toString(equation.lhs) + " = " + toString(equation.rhs);
}
