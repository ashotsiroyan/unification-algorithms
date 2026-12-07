#include "unification.h"

namespace {

bool equal(const TermPtr& a, const TermPtr& b) {
    if (a == b) {
        return true;
    }
    if (a->kind != b->kind || a->name != b->name || a->arity() != b->arity()) {
        return false;
    }
    for (std::size_t i = 0; i < a->arity(); ++i) {
        if (!equal(a->args[i], b->args[i])) {
            return false;
        }
    }
    return true;
}

// Removes duplicates, keeping the first occurrence of each term (sets have no repeated elements).
TermSet distinct(const TermSet& terms) {
    TermSet result;
    for (const TermPtr& term : terms) {
        bool seen = false;
        for (const TermPtr& kept : result) {
            if (equal(term, kept)) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            result.push_back(term);
        }
    }
    return result;
}

bool occurs(const std::string& variable, const TermPtr& term) {
    if (term->isVariable()) {
        return term->name == variable;
    }
    for (const TermPtr& arg : term->args) {
        if (occurs(variable, arg)) {
            return true;
        }
    }
    return false;
}

// Applies the substitution once. The substitutions built here are idempotent
// (no bound variable occurs in any binding), so one pass is enough.
TermPtr substitute(const Substitution& substitution, const TermPtr& term) {
    if (term->isVariable()) {
        auto it = substitution.find(term->name);
        return it != substitution.end() ? it->second : term;
    }
    if (term->isConstant()) {
        return term;
    }
    std::vector<TermPtr> args;
    args.reserve(term->arity());
    for (const TermPtr& arg : term->args) {
        args.push_back(substitute(substitution, arg));
    }
    return Term::function(term->name, std::move(args));
}

TermSet substitute(const Substitution& substitution, const TermSet& terms) {
    TermSet result;
    result.reserve(terms.size());
    for (const TermPtr& term : terms) {
        result.push_back(substitute(substitution, term));
    }
    return result;
}

// The disagreement set of W: scan the expressions left to right until the first
// symbol position where they do not all agree, and collect the subexpressions
// that begin at that position. Returns an empty set if W has no disagreement.
TermSet disagreementSet(const TermSet& terms) {
    const TermPtr& first = terms.front();
    for (const TermPtr& term : terms) {
        if (term->kind != first->kind || term->name != first->name || term->arity() != first->arity()) {
            return distinct(terms);
        }
    }
    for (std::size_t i = 0; i < first->arity(); ++i) {
        TermSet column;
        column.reserve(terms.size());
        for (const TermPtr& term : terms) {
            column.push_back(term->args[i]);
        }
        TermSet disagreement = disagreementSet(column);
        if (!disagreement.empty()) {
            return disagreement;
        }
    }
    return {};
}

// Robinson's algorithm for a single set W, continuing from the substitution
// `sigma` found so far (Step 1 normally starts with sigma = ε).
bool unifySet(const TermSet& set, Substitution& sigma, std::string& failureReason) {
    // Step 1: W_k = W·sigma.
    TermSet w = distinct(substitute(sigma, set));

    // Step 2: stop with success once W_k is a singleton.
    while (w.size() > 1) {
        TermSet d = disagreementSet(w);

        // Step 3: find a variable v_k and a term t_k in D_k such that v_k does not occur in t_k.
        const TermPtr* v = nullptr;
        const TermPtr* t = nullptr;
        for (const TermPtr& candidateV : d) {
            if (!candidateV->isVariable()) {
                continue;
            }
            for (const TermPtr& candidateT : d) {
                if (candidateT != candidateV && !occurs(candidateV->name, candidateT)) {
                    v = &candidateV;
                    t = &candidateT;
                    break;
                }
            }
            if (v) {
                break;
            }
        }
        if (!v) {
            failureReason = "disagreement set " + toString(d) +
                            " has no variable v and term t with v not occurring in t";
            return false;
        }

        // Step 4: sigma_{k+1} = sigma_k{t_k/v_k} and W_{k+1} = W_k{t_k/v_k}.
        Substitution step{{(*v)->name, *t}};
        for (auto& [variable, binding] : sigma) {
            binding = substitute(step, binding);
        }
        sigma[(*v)->name] = *t;
        w = distinct(substitute(step, w));

        // Step 5: k = k + 1, back to Step 2.
    }
    return true;
}

} // namespace

// Unifies the sets one after another: each set is unified under the substitution
// found for the previous ones, so the final sigma unifies every set.
UnificationResult robinsonUnify(const UnificationProblem& problem) {
    UnificationResult result;
    for (const TermSet& set : problem.sets) {
        if (!unifySet(set, result.unifier, result.failureReason)) {
            result.unifier.clear();
            return result;
        }
    }
    result.success = true;
    return result;
}
