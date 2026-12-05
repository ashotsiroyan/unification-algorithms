#include <iostream>
#include <iterator>
#include <optional>
#include <string>

#include "unification.h"

namespace {

const Algorithm kAlgorithms[] = {
    Algorithm::Robinson,
    Algorithm::MartelliMontanari,
    Algorithm::PatersonWegman,
};

const char* algorithmName(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::Robinson: return "Robinson";
        case Algorithm::MartelliMontanari: return "Martelli-Montanari";
        case Algorithm::PatersonWegman: return "Paterson-Wegman";
    }
    return "";
}

std::string trim(const std::string& text) {
    const char* whitespace = " \t\r\n";
    std::size_t begin = text.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(whitespace);
    return text.substr(begin, end - begin + 1);
}

// Prints the prompt and reads one line. Returns nullopt at end of input.
std::optional<std::string> readLine() {
    std::cout << "> " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return std::nullopt;
    }
    return trim(line);
}

// Asks until a valid menu number is entered. Returns nullopt at end of input.
std::optional<Algorithm> readAlgorithm() {
    std::cout << "Choose a unification algorithm:\n";
    for (std::size_t i = 0; i < std::size(kAlgorithms); ++i) {
        std::cout << "  " << i + 1 << ") " << algorithmName(kAlgorithms[i]) << "\n";
    }

    while (std::optional<std::string> line = readLine()) {
        if (line->size() == 1 && (*line)[0] >= '1' && (*line)[0] < char('1' + std::size(kAlgorithms))) {
            return kAlgorithms[(*line)[0] - '1'];
        }
        std::cout << "Please enter a number from 1 to " << std::size(kAlgorithms) << ".\n";
    }
    return std::nullopt;
}

// Reads equations and sets until an empty line or end of input.
// Each line is checked as soon as it is entered, together with the lines
// accepted so far (so arity mismatches across lines are caught too).
// An invalid line is reported and dropped; the user can re-enter it.
UnificationProblem readProblem() {
    std::cout << "\nEnter equations or sets of expressions to unify, e.g.\n"
                 "  f(x, a) = f(b, y)\n"
                 "  {P(x, f(y, z)), P(x, a), P(x, g(h(k(x))))}\n"
                 "Variables start with u-z, constants with a-e; other names are functions or predicates.\n"
                 "One per line or separated by ';'. Finish with an empty line.\n";

    UnificationProblem problem;
    std::string acceptedText;

    while (std::optional<std::string> line = readLine()) {
        if (line->empty()) {
            if (!problem.sets.empty()) {
                break;
            }
            std::cout << "Enter at least one equation or set.\n";
            continue;
        }

        std::string candidate = acceptedText.empty() ? *line : acceptedText + "\n" + *line;
        try {
            problem = parseProblem(candidate);
            acceptedText = std::move(candidate);
        } catch (const ParseError& error) {
            std::cout << "Error: " << error.what() << "\nThat line was not added.\n";
        }
    }
    return problem;
}

} // namespace

int main() {
    std::optional<Algorithm> algorithm = readAlgorithm();
    if (!algorithm) {
        std::cerr << "\nNo algorithm chosen.\n";
        return 1;
    }

    UnificationProblem problem = readProblem();
    if (problem.sets.empty()) {
        std::cerr << "\nNo equations or sets given.\n";
        return 1;
    }

    std::cout << "\nUnifying with " << algorithmName(*algorithm) << ":\n";
    for (const TermSet& set : problem.sets) {
        std::cout << "  " << toString(set) << "\n";
    }

    // TODO: run the chosen algorithm and print the result once implemented.
    return 0;
}
