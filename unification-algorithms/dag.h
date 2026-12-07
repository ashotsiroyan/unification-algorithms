#pragma once

#include <map>
#include <tuple>
#include <vector>

#include "unification.h"

class TermDag {
public:
    using NodeId = std::size_t;

    struct Node {
        Term::Kind kind;
        std::string name;
        std::vector<NodeId> children;   // arguments, in order; may repeat, e.g. f(x, x)
        std::vector<NodeId> parents;    // nodes that have this one as an argument, each listed once

        bool isVariable() const { return kind == Term::Kind::Variable; }
        bool isConstant() const { return kind == Term::Kind::Constant; }
        bool isFunction() const { return kind == Term::Kind::Function; }
        std::size_t arity() const { return children.size(); }
    };

    // Maps variable nodes to the nodes they are bound to; index with a NodeId.
    // Bindings may refer to other bound variables (a triangular substitution),
    // as long as following them never leads back to the same variable.
    using Bindings = std::vector<std::optional<NodeId>>;

    TermDag() = default;

    // Builds the graph for every expression in the problem. The roots of
    // problem.sets[i] are sets()[i], in the same order (equal expressions
    // within a set map to the same root).
    explicit TermDag(const UnificationProblem& problem);

    // Adds a term, reusing the nodes of any subterms already in the graph.
    NodeId add(const TermPtr& term);

    const Node& node(NodeId id) const { return nodes[id]; }
    std::size_t size() const { return nodes.size(); }
    const std::vector<std::vector<NodeId>>& sets() const { return setRoots; }

    // All variable nodes, in the order they were first added.
    const std::vector<NodeId>& variables() const { return variableNodes; }

    // Converts a node back to a term. Shared nodes become shared TermPtrs, so the
    // result uses memory linear in the graph size even if, written out as text,
    // the term is exponentially long.
    TermPtr toTerm(NodeId id) const;

    // Converts bindings to a Substitution, resolving bindings that refer to other
    // bound variables so the result can be applied in one pass. Shares subterms
    // like toTerm. Asserts if the bindings are cyclic (a failed occurs check).
    Substitution toSubstitution(const Bindings& bindings) const;

private:
    // Identifies a node by its symbol and argument nodes.
    using Key = std::tuple<Term::Kind, std::string, std::vector<NodeId>>;

    std::vector<Node> nodes;
    std::map<Key, NodeId> index;
    std::vector<NodeId> variableNodes;
    std::vector<std::vector<NodeId>> setRoots;

    TermPtr build(NodeId id, const Bindings& bindings,
                  std::vector<TermPtr>& memo, std::vector<bool>& inProgress) const;
};
