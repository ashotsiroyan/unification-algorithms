#include "term.h"

#include <cassert>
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
            problem.sets.push_back(peekIs('{') ? parseSet() : parseEquation());
            skipSpaces();
            if (!atEnd() && !isSeparator(text[pos])) {
                fail("expected ';' or newline between equations or sets");
            }
        }
        if (problem.sets.empty()) {
            fail("no equations or sets given");
        }
        return problem;
    }

    // Parses {E1, ..., En} with n >= 2.
    TermSet parseSet() {
        std::size_t start = pos;
        expect('{');
        TermSet set;
        do {
            set.push_back(parseTerm());
        } while (consume(','));
        expect('}');

        if (set.size() < 2) {
            fail("a set needs at least two expressions to unify", start);
        }
        return set;
    }

    // Parses s = t as the set {s, t}.
    TermSet parseEquation() {
        TermPtr lhs = parseTerm();
        expect('=');
        TermPtr rhs = parseTerm();
        return {lhs, rhs};
    }

    TermPtr parseTerm() {
        skipSpaces();
        std::size_t start = pos;
        std::string name = parseIdentifier();
        bool hasArguments = consume('(');

        switch (symbolKind(name)) {
            case Term::Kind::Variable:
                if (hasArguments) {
                    fail("variable '" + name + "' cannot have arguments (names starting with u-z are variables)", start);
                }
                return Term::variable(std::move(name));
            case Term::Kind::Constant:
                if (hasArguments) {
                    fail("constant '" + name + "' cannot have arguments (names starting with a-e are constants)", start);
                }
                return Term::constant(std::move(name));
            case Term::Kind::Function:
                if (!hasArguments) {
                    fail("function or predicate '" + name + "' needs arguments", start);
                }
                break;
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
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '\'';
    }

    // Classifies a name by its first character (see the naming convention in term.h).
    static Term::Kind symbolKind(const std::string& name) {
        char first = name[0];
        if (first >= 'u' && first <= 'z') {
            return Term::Kind::Variable;
        }
        if ((first >= 'a' && first <= 'e') || std::isdigit(static_cast<unsigned char>(first))) {
            return Term::Kind::Constant;
        }
        return Term::Kind::Function;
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
        if (atEnd()) {
            fail("unexpected end of input, expected a term");
        }
        // Names start with a letter or digit; '_' and '\'' may only follow.
        if (!std::isalnum(static_cast<unsigned char>(text[pos]))) {
            fail("expected a term");
        }
        std::size_t start = pos;
        while (!atEnd() && isIdentifierChar(text[pos])) {
            ++pos;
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

std::string toString(const TermSet& set) {
    std::string result = "{";
    for (std::size_t i = 0; i < set.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += toString(set[i]);
    }
    return result + "}";
}
