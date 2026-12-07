#include "dag.h"

#include <algorithm>
#include <cassert>

TermDag::TermDag(const UnificationProblem& problem) {
    for (const TermSet& set : problem.sets) {
        std::vector<NodeId> roots;
        for (const TermPtr& term : set) {
            NodeId root = add(term);
            if (std::find(roots.begin(), roots.end(), root) == roots.end()) {
                roots.push_back(root);
            }
        }
        setRoots.push_back(std::move(roots));
    }
}

TermDag::NodeId TermDag::add(const TermPtr& term) {
    std::vector<NodeId> children;
    children.reserve(term->arity());
    for (const TermPtr& arg : term->args) {
        children.push_back(add(arg));
    }

    Key key{term->kind, term->name, children};
    auto [it, inserted] = index.emplace(std::move(key), nodes.size());
    if (!inserted) {
        return it->second;
    }

    NodeId id = it->second;
    for (NodeId child : children) {
        // The new node is the newest parent of each child, so a repeated
        // argument, as in f(x, x), would show up at the back.
        if (nodes[child].parents.empty() || nodes[child].parents.back() != id) {
            nodes[child].parents.push_back(id);
        }
    }
    nodes.push_back(Node{term->kind, term->name, std::move(children), {}});
    if (term->isVariable()) {
        variableNodes.push_back(id);
    }
    return id;
}

TermPtr TermDag::toTerm(NodeId id) const {
    std::vector<TermPtr> memo(nodes.size());
    std::vector<bool> inProgress(nodes.size());
    return build(id, {}, memo, inProgress);
}

Substitution TermDag::toSubstitution(const Bindings& bindings) const {
    std::vector<TermPtr> memo(nodes.size());
    std::vector<bool> inProgress(nodes.size());
    Substitution substitution;
    for (NodeId variable : variableNodes) {
        if (variable < bindings.size() && bindings[variable]) {
            substitution[nodes[variable].name] = build(variable, bindings, memo, inProgress);
        }
    }
    return substitution;
}

// Builds the term for a node with bindings applied, memoizing each node so
// shared nodes are built once and shared in the result.
TermPtr TermDag::build(NodeId id, const Bindings& bindings, std::vector<TermPtr>& memo,
                       std::vector<bool>& inProgress) const {
    if (memo[id]) {
        return memo[id];
    }
    assert(!inProgress[id] && "cyclic bindings: a variable is bound to a term containing itself");
    inProgress[id] = true;

    const Node& node = nodes[id];
    TermPtr result;
    if (node.isVariable() && id < bindings.size() && bindings[id]) {
        result = build(*bindings[id], bindings, memo, inProgress);
    } else if (node.isVariable()) {
        result = Term::variable(node.name);
    } else if (node.isConstant()) {
        result = Term::constant(node.name);
    } else {
        std::vector<TermPtr> args;
        args.reserve(node.arity());
        for (NodeId child : node.children) {
            args.push_back(build(child, bindings, memo, inProgress));
        }
        result = Term::function(node.name, std::move(args));
    }

    inProgress[id] = false;
    memo[id] = result;
    return result;
}
