#import <XCTest/XCTest.h>

#include <functional>
#include <string>

// The command-line target can't be linked into a test bundle, so the parser
// is compiled directly into this file.
#include "../unification-algorithms/term.cpp"

// Renders a term with its kind tagged on every node, e.g. "F:f(V:x,C:a)",
// so tests check structure and kinds, not just the printed text.
static std::string describe(const TermPtr& term) {
    std::string result = term->isVariable() ? "V:" : term->isConstant() ? "C:" : "F:";
    result += term->name;
    if (!term->args.empty()) {
        result += '(';
        for (std::size_t i = 0; i < term->args.size(); ++i) {
            if (i > 0) {
                result += ',';
            }
            result += describe(term->args[i]);
        }
        result += ')';
    }
    return result;
}

// Runs body and returns the ParseError message, or "" if nothing was thrown.
static std::string parseErrorOf(const std::function<void()>& body) {
    try {
        body();
    } catch (const ParseError& error) {
        return error.what();
    }
    return "";
}

#define AssertStringEqual(actual, expected) \
    XCTAssertEqualObjects(@((actual).c_str()), @(expected))

#define AssertParseError(body, expectedMessage) \
    AssertStringEqual(parseErrorOf([&] { body; }), expectedMessage)

@interface ParserTests : XCTestCase
@end

@implementation ParserTests

#pragma mark - Terms

- (void)testVariablesStartWithUToZ {
    AssertStringEqual(describe(parseTerm("x")), "V:x");
    AssertStringEqual(describe(parseTerm("u")), "V:u");
    AssertStringEqual(describe(parseTerm("y1")), "V:y1");
    AssertStringEqual(describe(parseTerm("z'")), "V:z'");
    AssertStringEqual(describe(parseTerm("w_2")), "V:w_2");
}

- (void)testConstantsStartWithAToEOrDigit {
    AssertStringEqual(describe(parseTerm("a")), "C:a");
    AssertStringEqual(describe(parseTerm("e")), "C:e");
    AssertStringEqual(describe(parseTerm("b2")), "C:b2");
    AssertStringEqual(describe(parseTerm("apple")), "C:apple");
    AssertStringEqual(describe(parseTerm("0")), "C:0");
    AssertStringEqual(describe(parseTerm("42")), "C:42");

    TermPtr constant = parseTerm("a");
    XCTAssertTrue(constant->isConstant());
    XCTAssertEqual(constant->arity(), 0u);
}

- (void)testFunctionsAndPredicates {
    AssertStringEqual(describe(parseTerm("f(x)")), "F:f(V:x)");
    AssertStringEqual(describe(parseTerm("g(h(k(x)))")), "F:g(F:h(F:k(V:x)))");
    AssertStringEqual(describe(parseTerm("P(x, f(y, z))")), "F:P(V:x,F:f(V:y,V:z))");
    AssertStringEqual(describe(parseTerm("Q(a)")), "F:Q(C:a)");
    AssertStringEqual(describe(parseTerm("nil(x)")), "F:nil(V:x)");

    TermPtr function = parseTerm("P(x, a, g(0))");
    XCTAssertTrue(function->isFunction());
    XCTAssertEqual(function->arity(), 3u);
}

- (void)testWhitespaceIsIgnored {
    AssertStringEqual(describe(parseTerm("  f ( x ,a\t)  ")), "F:f(V:x,C:a)");
}

- (void)testToStringRoundTrip {
    for (std::string text : {"x", "a", "f(x', a, g(0, y))", "P(x, g(h(k(x))))"}) {
        AssertStringEqual(toString(parseTerm(text)), text.c_str());
    }
    AssertStringEqual(toString(parseTerm("f( x,a )")), "f(x, a)");
}

#pragma mark - Equations and problems

- (void)testEquationBecomesTwoElementSet {
    UnificationProblem problem = parseProblem("f(x, a) = f(b, y)");
    XCTAssertEqual(problem.sets.size(), 1u);
    XCTAssertEqual(problem.sets[0].size(), 2u);
    AssertStringEqual(describe(problem.sets[0][0]), "F:f(V:x,C:a)");
    AssertStringEqual(describe(problem.sets[0][1]), "F:f(C:b,V:y)");
    AssertStringEqual(toString(problem.sets[0]), "{f(x, a), f(b, y)}");
}

- (void)testProblemSeparators {
    UnificationProblem problem = parseProblem("x = a; y = b\nf(z) = f(c)");
    XCTAssertEqual(problem.sets.size(), 3u);
    AssertStringEqual(toString(problem.sets[0]), "{x, a}");
    AssertStringEqual(toString(problem.sets[1]), "{y, b}");
    AssertStringEqual(toString(problem.sets[2]), "{f(z), f(c)}");
}

- (void)testProblemIgnoresBlankLinesAndExtraSeparators {
    UnificationProblem problem = parseProblem("\n\n  x = a ;;\r\n\n  y = b;\n");
    XCTAssertEqual(problem.sets.size(), 2u);
    AssertStringEqual(toString(problem.sets[0]), "{x, a}");
    AssertStringEqual(toString(problem.sets[1]), "{y, b}");
}

#pragma mark - Sets

- (void)testSetKeepsAllExpressions {
    UnificationProblem problem = parseProblem("{P(x, f(y, z)), P(x, a), P(x, g(h(k(x))))}");
    XCTAssertEqual(problem.sets.size(), 1u);
    XCTAssertEqual(problem.sets[0].size(), 3u);
    AssertStringEqual(toString(problem.sets[0]), "{P(x, f(y, z)), P(x, a), P(x, g(h(k(x))))}");
}

- (void)testSetOfTwoExpressions {
    UnificationProblem problem = parseProblem("  { f(x) ,f(a) }  ");
    XCTAssertEqual(problem.sets.size(), 1u);
    AssertStringEqual(toString(problem.sets[0]), "{f(x), f(a)}");
}

- (void)testSetsAndEquationsMixed {
    UnificationProblem problem = parseProblem("{P(x), P(a), P(b)}; y = b\nz = c");
    XCTAssertEqual(problem.sets.size(), 3u);
    AssertStringEqual(toString(problem.sets[0]), "{P(x), P(a), P(b)}");
    AssertStringEqual(toString(problem.sets[1]), "{y, b}");
    AssertStringEqual(toString(problem.sets[2]), "{z, c}");
}

#pragma mark - Errors

- (void)testEmptyInput {
    AssertParseError(parseProblem(""), "line 1, column 1: no equations or sets given");
    AssertParseError(parseProblem(" \n ;\n"), "line 3, column 1: no equations or sets given");
    AssertParseError(parseTerm(""), "line 1, column 1: unexpected end of input, expected a term");
}

- (void)testFunctionWithoutArguments {
    AssertParseError(parseTerm("f"), "line 1, column 1: function or predicate 'f' needs arguments");
    AssertParseError(parseTerm("P"), "line 1, column 1: function or predicate 'P' needs arguments");
    AssertParseError(parseTerm("f()"), "line 1, column 3: expected a term");
}

- (void)testUppercaseIsNotAVariable {
    AssertParseError(parseTerm("X"), "line 1, column 1: function or predicate 'X' needs arguments");
}

- (void)testVariableWithArguments {
    AssertParseError(parseTerm("x(a)"),
                     "line 1, column 1: variable 'x' cannot have arguments (names starting with u-z are variables)");
}

- (void)testConstantWithArguments {
    AssertParseError(parseTerm("a(x)"),
                     "line 1, column 1: constant 'a' cannot have arguments (names starting with a-e are constants)");
}

- (void)testNamesMustStartWithLetterOrDigit {
    AssertParseError(parseTerm("_x"), "line 1, column 1: expected a term");
    AssertParseError(parseTerm("'x"), "line 1, column 1: expected a term");
}

- (void)testMalformedTerms {
    AssertParseError(parseTerm("f(x"), "line 1, column 4: expected ')'");
    AssertParseError(parseTerm("f(x,)"), "line 1, column 5: expected a term");
    AssertParseError(parseTerm("f(x a)"), "line 1, column 5: expected ')'");
    AssertParseError(parseTerm("(x)"), "line 1, column 1: expected a term");
    AssertParseError(parseTerm("f(x) b"), "line 1, column 6: unexpected 'b'");
}

- (void)testMalformedEquations {
    AssertParseError(parseProblem("f(x)"), "line 1, column 5: expected '='");
    AssertParseError(parseProblem("f(x) ="), "line 1, column 7: unexpected end of input, expected a term");
    AssertParseError(parseProblem("x = a = b"), "line 1, column 7: expected ';' or newline between equations or sets");
}

- (void)testMalformedSets {
    AssertParseError(parseProblem("{f(x)}"), "line 1, column 1: a set needs at least two expressions to unify");
    AssertParseError(parseProblem("{}"), "line 1, column 2: expected a term");
    AssertParseError(parseProblem("{f(x), f(a)"), "line 1, column 12: expected '}'");
    AssertParseError(parseProblem("{f(x), f(a)} = f(b)"), "line 1, column 14: expected ';' or newline between equations or sets");
}

- (void)testInconsistentArity {
    AssertParseError(parseTerm("f(f(a, b))"), "line 1, column 1: symbol 'f' used with 1 argument(s), but with 2 elsewhere");
    AssertParseError(parseProblem("f(x) = f(a, b)"), "line 1, column 8: symbol 'f' used with 2 argument(s), but with 1 elsewhere");
}

- (void)testArityIsCheckedWithinSet {
    AssertParseError(parseProblem("{P(x), P(x, a)}"), "line 1, column 8: symbol 'P' used with 2 argument(s), but with 1 elsewhere");
}

- (void)testArityIsCheckedAcrossLines {
    AssertParseError(parseProblem("f(x) = f(a)\ng(y) = f(a, b)"),
                     "line 2, column 8: symbol 'f' used with 2 argument(s), but with 1 elsewhere");
}

- (void)testSeparateParsesDoNotShareArities {
    XCTAssertNoThrow(parseTerm("f(a)"));
    XCTAssertNoThrow(parseTerm("f(a, b)"));
}

@end
