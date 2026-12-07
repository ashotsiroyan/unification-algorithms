#include "dag.h"

namespace {

using NodeId = TermDag::NodeId;

// Paterson-Wegman linear unification on a shared term DAG.
class PatersonWegman {
public:
    explicit PatersonWegman(const TermDag& dag)
        : dag(dag), edges(dag.size()), pointer(dag.size()), complete(dag.size()), bindings(dag.size()) {
        for (const std::vector<NodeId>& roots : dag.sets()) {
            for (std::size_t i = 1; i < roots.size(); ++i) {
                addEdge(roots[0], roots[i]);
            }
        }
    }

    bool run() {
        for (NodeId id = 0; id < dag.size(); ++id) {
            if (!dag.node(id).isVariable() && !complete[id] && !finish(id)) {
                return false;
            }
        }
        for (NodeId id : dag.variables()) {
            if (!complete[id] && !finish(id)) {
                return false;
            }
        }
        return true;
    }

    const TermDag::Bindings& unifier() const { return bindings; }
    const std::string& failure() const { return failureReason; }

private:
    const TermDag& dag;
    std::vector<std::vector<NodeId>> edges;      // undirected unification edges
    std::vector<std::optional<NodeId>> pointer;  // representative of the class being collected
    std::vector<bool> complete;                  // the node's class has been finished
    TermDag::Bindings bindings;
    std::string failureReason;

    void addEdge(NodeId a, NodeId b) {
        if (a != b) {
            edges[a].push_back(b);
            edges[b].push_back(a);
        }
    }

    bool finish(NodeId r) {
        if (pointer[r]) {
            return failCycle(r);
        }

        std::vector<NodeId> members;
        std::vector<NodeId> stack{r};
        pointer[r] = r;

        while (!stack.empty()) {
            NodeId s = stack.back();
            stack.pop_back();
            members.push_back(s);

            const TermDag::Node& rootNode = dag.node(r);
            const TermDag::Node& node = dag.node(s);
            if (!node.isVariable() &&
                (node.kind != rootNode.kind || node.name != rootNode.name || node.arity() != rootNode.arity())) {
                failureReason = "symbol clash: " + toString(dag.toTerm(r)) + " and " + toString(dag.toTerm(s)) +
                                " have different function symbols";
                return false;
            }

            // Classes above this one must be finished first.
            for (NodeId parent : node.parents) {
                if (!complete[parent] && !finish(parent)) {
                    return false;
                }
            }

            // Pull in everything this node must be equal to. A node already
            // claimed by another unfinished class means the classes form a cycle.
            for (NodeId other : edges[s]) {
                if (!pointer[other]) {
                    pointer[other] = r;
                    stack.push_back(other);
                } else if (*pointer[other] != r) {
                    return failCycle(other);
                }
            }

            if (s != r) {
                if (node.isVariable()) {
                    bindings[s] = r;
                } else {
                    for (std::size_t i = 0; i < node.arity(); ++i) {
                        addEdge(rootNode.children[i], node.children[i]);
                    }
                }
            }
        }

        for (NodeId member : members) {
            complete[member] = true;
        }
        return true;
    }

    bool failCycle(NodeId id) {
        failureReason = "occurs check: " + toString(dag.toTerm(id)) +
                        " would have to contain itself";
        return false;
    }
};

} // namespace

UnificationResult patersonWegmanUnify(const UnificationProblem& problem) {
    TermDag dag(problem);
    PatersonWegman algorithm(dag);

    UnificationResult result;
    if (!algorithm.run()) {
        result.failureReason = algorithm.failure();
        return result;
    }
    result.success = true;
    result.unifier = dag.toSubstitution(algorithm.unifier());
    return result;
}
