#pragma once

#include <map>
#include <string>

#include "term.h"

// Maps variable names to the terms they are bound to.
using Substitution = std::map<std::string, TermPtr>;

// Shared output for all unification algorithms.
struct UnificationResult {
    bool success = false;

    Substitution unifier;

    std::string failureReason;
};

enum class Algorithm { Robinson, MartelliMontanari, PatersonWegman };

UnificationResult robinsonUnify(const UnificationProblem& problem);            // robinson.cpp
UnificationResult martelliMontanariUnify(const UnificationProblem& problem);   // martelli.cpp
UnificationResult patersonWegmanUnify(const UnificationProblem& problem);      // paterson.cpp
