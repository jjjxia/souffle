/*
 * Souffle - A Datalog Compiler
 * Copyright (c) 2017, The Souffle Developers. All rights reserved.
 * Licensed under the Universal Permissive License v 1.0 as shown at:
 * - https://opensource.org/licenses/UPL
 * - <souffle root>/licenses/SOUFFLE-UPL.txt
 */

/************************************************************************
 *
 * @file MagicSet.h
 *
 * Define classes and functionality related to the magic set transformation.
 *
 ***********************************************************************/

#pragma once

#include "ast/Atom.h"
#include "ast/BinaryConstraint.h"
#include "ast/Clause.h"
#include "ast/QualifiedName.h"
#include "ast/transform/Pipeline.h"
#include "ast/transform/RemoveRedundantRelations.h"
#include "ast/transform/Transformer.h"
#include "souffle/utility/ContainerUtil.h"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace souffle::ast {
class BindingStore;
class Program;
class TranslationUnit;
}  // namespace souffle::ast

namespace souffle::ast::transform {

/**
 * Dependency-graph abstract domain used by the magic-set cost model.
 *
 * The graph tracks an upper bound for the number of distinct values in each
 * field, and directed dependencies X -> Y labelled with the average fanout of
 * Y values for each X value. These operations mirror the relation-algebra
 * cases used by cost-aware magic-set planning.
 */
class MagicSetCostGraph {
public:
    void setColumnSize(std::string field, double size);

    std::optional<double> getColumnSize(const std::string& field) const;

    void setCardinalityCap(double cardinality);

    std::optional<double> getCardinalityCap() const {
        return cardinalityCap;
    }

    void addDependency(std::string from, std::string to, double fanout);

    std::optional<double> getDependency(const std::string& from, const std::string& to) const;

    void selectFieldEquality(const std::string& lhs, const std::string& rhs);

    void selectConstantEquality(const std::string& field);

    bool hasField(const std::string& field) const;

    std::set<std::string> getFields() const;

    std::optional<double> estimateSize() const;

    bool approximatelyEquals(const MagicSetCostGraph& other) const;

    static MagicSetCostGraph intersection(const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs);

    static MagicSetCostGraph setUnion(const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs);

    static MagicSetCostGraph cartesianProduct(const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs);

    static MagicSetCostGraph conjunction(const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs);

    static MagicSetCostGraph widen(
            const MagicSetCostGraph& previous, const MagicSetCostGraph& next, double limit);

    MagicSetCostGraph renameFields(const std::map<std::string, std::string>& fieldMap) const;

    MagicSetCostGraph project(const std::set<std::string>& fields) const;

private:
    using Edge = std::pair<std::string, std::string>;

    static Edge edge(std::string from, std::string to);

    void addRawDependency(Edge edge, double fanout);

    std::map<std::string, double> columnSizes;
    std::map<Edge, double> dependencies;
    std::set<Edge> equalities;
    std::optional<double> cardinalityCap;
};

/**
 * Cardinality estimates for one SIPS planning step.
 *
 * Unknown estimates deliberately remain unknown. The planner can use exact
 * local facts and binding information without pretending that missing
 * column-level statistics are available. Schema estimates can be supplied
 * with `.pragma "magic-cardinality" "Relation=100,OtherRelation=10"` and
 * `.pragma "magic-distinct" "Relation:0=50"` or direct access estimates with
 * `.pragma "magic-fanout" "Relation:0=2,Relation:0+1=1"`.
 */
class MagicSetSipsCostModel {
public:
    struct Estimate {
        std::optional<double> cardinality;
        double boundRatio;
    };

    explicit MagicSetSipsCostModel(
            const Program& program, std::map<std::string, double> relationCardinalities = {});

    Estimate estimate(const Atom& atom, const BindingStore& bindings) const;

    std::optional<double> estimateCardinality(const QualifiedName& name) const;

    std::optional<double> estimateAdornment(
            const QualifiedName& name, std::size_t arity, const std::string& adornmentMarker) const;

    bool hasBindingSensitiveAdornmentEstimate(
            const QualifiedName& name, std::size_t arity, const std::string& adornmentMarker) const;

    bool isBetter(const Atom& lhs, const Atom& rhs, const BindingStore& bindings) const;

    bool isKnownNonEmptyFactOnly(const QualifiedName& name) const;

private:
    static std::string getAnnotationName(const QualifiedName& name);

    std::optional<std::size_t> getAnnotatedCardinality(const QualifiedName& name) const;

    std::optional<std::size_t> getFactOnlyCardinality(const QualifiedName& name) const;

    std::optional<double> getAnnotatedDistinctValues(const Atom& atom, const BindingStore& bindings) const;

    std::optional<double> getAnnotatedFanout(const Atom& atom, const BindingStore& bindings) const;

    const Program& program;
    std::map<std::string, std::size_t> annotatedCardinalities;
    std::map<std::string, double> externalCardinalities;
    std::map<std::string, std::map<std::size_t, double>> annotatedDistinctValues;
    std::map<std::string, std::map<std::set<std::size_t>, double>> annotatedFanouts;
};

/**
 * A SIPS plan for one clause.
 *
 * Each step records a body atom together with the atoms that precede it in the
 * chosen sideways information-passing strategy. This represents the SIPS/body
 * planning phase used by the magic-set transformation: adornment may choose a
 * binding- or cost-aware order, while the core rewrite can still preserve an
 * existing adorned clause order when no new plan is being constructed.
 */
class MagicSetSipsPlan {
public:
    struct Step {
        const Atom* atom;
        std::vector<const Atom*> predecessors;
        std::set<std::string> passedVariables;
    };

    explicit MagicSetSipsPlan(const Clause& clause);

    /**
     * Preserve the current clause order while recording the variables passed
     * by the head adornment and left-prefix predecessors to each body atom.
     */
    static MagicSetSipsPlan createFromClauseOrder(
            const Clause& clause, const std::string& headAdornment = "");

    /**
     * Construct a binding-aware plan for adornment.
     *
     * At each step, prefer atoms with the greatest ratio of currently bound
     * arguments. Ties retain source order.
     */
    static MagicSetSipsPlan createBindingAware(const Clause& clause, const std::string& headAdornment);

    /**
     * Construct a context-sensitive plan using conservative cardinality
     * estimates. Unknown estimates fall back to the binding-aware order.
     */
    static MagicSetSipsPlan createCostAware(
            const Program& program, const Clause& clause, const std::string& headAdornment);

    const std::vector<const Literal*>& getOrderedLiterals() const {
        return orderedLiterals;
    }

    const std::vector<Step>& getSteps() const {
        return steps;
    }

private:
    MagicSetSipsPlan() = default;

    static MagicSetSipsPlan create(
            const Clause& clause, const std::string& headAdornment, const MagicSetSipsCostModel* costModel);

    std::vector<const Literal*> orderedLiterals;
    std::vector<Step> steps;
};

/**
 * Magic Set Transformation.
 * Involves four stages:
 *      (1) NormaliseDatabaseTransformer, for assumptions to hold
 *      (2) LabelDatabaseTransformer, to support negation
 *      (3) AdornDatabaseTransformer, to annotate information flow
 *      (4) MagicSetCoreTransformer, to perform the core magifying transformation
 *
 * Unless explicitly disabled, the transformer compares the estimated cost of
 * the source program with the estimated cost of the magic-transformed program
 * and keeps the source program when the magic plan appears more expensive. If
 * no estimate can be derived, it keeps the old magic-set behaviour for input
 * databases without statistics, but falls back for closed programs or programs
 * with partial cost statistics. This cost fallback is deliberately outside the
 * core transformation: it only decides whether to accept the transformed
 * program.
 */
class MagicSetTransformer : public PipelineTransformer {
public:
    class NormaliseDatabaseTransformer;
    class LabelDatabaseTransformer;
    class AdornDatabaseTransformer;
    class MagicSetCoreTransformer;

    MagicSetTransformer()
            : PipelineTransformer(mk<NormaliseDatabaseTransformer>(), mk<LabelDatabaseTransformer>(),
                      mk<RemoveRedundantRelationsTransformer>(), mk<AdornDatabaseTransformer>(),
                      mk<RemoveRedundantRelationsTransformer>(), mk<MagicSetCoreTransformer>()) {}

    std::string getName() const override {
        return "MagicSetTransformer";
    }

private:
    MagicSetTransformer* cloning() const override {
        return new MagicSetTransformer();
    }

    bool transform(TranslationUnit& tu) override;

    /** Determines whether any part of the MST should be run. */
    static bool shouldRun(const TranslationUnit& tu);

    /**
     * Gets the set of relations that are trivially computable,
     * and so should not be magic-set.
     */
    static UnorderedQualifiedNameSet getTriviallyIgnoredRelations(const TranslationUnit& tu);

    /**
     * Gets the set of relations to weakly ignore during the MST process.
     * Weakly-ignored relations cannot be adorned/magic'd.
     * Superset of strongly-ignored relations.
     */
    static UnorderedQualifiedNameSet getWeaklyIgnoredRelations(const TranslationUnit& tu);

    /**
     * Gets the set of relations to strongly ignore during the MST process.
     * Strongly-ignored relations cannot be safely duplicated without affecting semantics.
     */
    static UnorderedQualifiedNameSet getStronglyIgnoredRelations(const TranslationUnit& tu);

    /**
     * Gets the set of relations to not label.
     * The union of strongly and trivially ignored.
     */
    static UnorderedQualifiedNameSet getRelationsToNotLabel(const TranslationUnit& tu);
};

/**
 * Database normaliser for MST.
 * Effects:
 *  - Partitions database into [input|intermediate|queries]
 *  - Normalises all arguments and constraints
 * Prerequisite for adornment.
 */
class MagicSetTransformer::NormaliseDatabaseTransformer : public Transformer {
public:
    std::string getName() const override {
        return "NormaliseDatabaseTransformer";
    }

private:
    NormaliseDatabaseTransformer* cloning() const override {
        return new NormaliseDatabaseTransformer();
    }

    bool transform(TranslationUnit& translationUnit) override;

    /**
     * Partitions the input and output relations.
     * Program will no longer have relations that are both input and output.
     */
    static bool partitionIO(TranslationUnit& translationUnit);

    /**
     * Separates the IDB from the EDB, so that they are disjoint.
     * Program will no longer have input relations that appear as the head of clauses.
     */
    static bool extractIDB(TranslationUnit& translationUnit);

    /**
     * Extracts output relations into separate simple query relations,
     * so that they are unused in any other rules.
     * Programs will only contain output relations which:
     *      (1) have exactly one rule defining them
     *      (2) do not appear in other rules
     */
    static bool querifyOutputRelations(TranslationUnit& translationUnit);

    /**
     * Normalise all arguments within each clause.
     * All arguments in all clauses will now be either:
     *      (1) a variable, or
     *      (2) the RHS of a `<var> = <arg>` constraint
     */
    static bool normaliseArguments(TranslationUnit& translationUnit);
};

/**
 * Database labeller. Runs the magic-set labelling algorithm.
 * Necessary for supporting negation in MST.
 */
class MagicSetTransformer::LabelDatabaseTransformer : public PipelineTransformer {
public:
    class NegativeLabellingTransformer;
    class PositiveLabellingTransformer;

    LabelDatabaseTransformer()
            : PipelineTransformer(mk<NegativeLabellingTransformer>(), mk<PositiveLabellingTransformer>()) {}

    std::string getName() const override {
        return "LabelDatabaseTransformer";
    }

private:
    LabelDatabaseTransformer* cloning() const override {
        return new LabelDatabaseTransformer();
    }

    /** Check if a relation is negatively labelled. */
    static bool isNegativelyLabelled(const QualifiedName& name);
};

/**
 * Runs the first stage of the labelling algorithm.
 * Separates out negated appearances of relations from the main SCC graph, preventing them from affecting
 * stratification once magic dependencies are added.
 */
class MagicSetTransformer::LabelDatabaseTransformer::NegativeLabellingTransformer : public Transformer {
public:
    std::string getName() const override {
        return "NegativeLabellingTransformer";
    }

private:
    NegativeLabellingTransformer* cloning() const override {
        return new NegativeLabellingTransformer();
    }

    bool transform(TranslationUnit& translationUnit) override;

    /** Provide a unique name for negatively-labelled relations. */
    static QualifiedName getNegativeLabel(const QualifiedName& name);
};

/**
 * Runs the second stage of the labelling algorithm.
 * Separates out the dependencies of negatively labelled atoms from the main SCC graph, preventing them from
 * affecting stratification after magic.
 * Note: Negative labelling must have been run first.
 */
class MagicSetTransformer::LabelDatabaseTransformer::PositiveLabellingTransformer : public Transformer {
public:
    std::string getName() const override {
        return "PositiveLabellingTransformer";
    }

private:
    PositiveLabellingTransformer* cloning() const override {
        return new PositiveLabellingTransformer();
    }

    bool transform(TranslationUnit& translationUnit) override;

    /** Provide a unique name for a positively labelled relation copy. */
    static QualifiedName getPositiveLabel(const QualifiedName& name, std::size_t count);
};

/**
 * Database adornment.
 * Adorns the rules of a database with variable flow and binding information.
 * Prerequisite for the magic set transformation.
 */
class MagicSetTransformer::AdornDatabaseTransformer : public Transformer {
public:
    std::string getName() const override {
        return "AdornDatabaseTransformer";
    }

private:
    AdornDatabaseTransformer* cloning() const override {
        return new AdornDatabaseTransformer();
    }

    using adorned_predicate = std::pair<QualifiedName, std::string>;

    struct AdornedPredicateHash {
        std::size_t operator()(const adorned_predicate& pred) const {
            std::size_t seed = qnhasher(pred.first);
            seed ^= strhasher(pred.second) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            return seed;
        }
        std::hash<QualifiedName> qnhasher;
        std::hash<std::string> strhasher;
    };

    std::unordered_set<adorned_predicate, AdornedPredicateHash> headAdornmentsToDo;
    UnorderedQualifiedNameSet headAdornmentsSeen;
    UnorderedQualifiedNameSet weaklyIgnoredRelations;

    bool transform(TranslationUnit& translationUnit) override;

    /** Get the unique identifier corresponding to an adorned predicate. */
    static QualifiedName getAdornmentID(const QualifiedName& relName, const std::string& adornmentMarker);

    /** Add an adornment to the ToDo queue if it hasn't been processed before. */
    void queueAdornment(const QualifiedName& relName, const std::string& adornmentMarker) {
        auto adornmentID = getAdornmentID(relName, adornmentMarker);
        if (!contains(headAdornmentsSeen, adornmentID)) {
            headAdornmentsToDo.insert(std::make_pair(relName, adornmentMarker));
            headAdornmentsSeen.insert(adornmentID);
        }
    }

    /** Check if any more relations need to be adorned. */
    bool hasAdornmentToProcess() const {
        return !headAdornmentsToDo.empty();
    }

    /** Pop off the next predicate adornment to process. **/
    adorned_predicate nextAdornmentToProcess() {
        assert(hasAdornmentToProcess() && "no adornment to pop");
        auto headAdornment = *(headAdornmentsToDo.begin());
        headAdornmentsToDo.erase(headAdornmentsToDo.begin());
        return headAdornment;
    }

    /**
     * Remove bound fields that do not improve the estimated target access. This is a conservative
     * BoundVariables/projection step: equality-proven redundant fields are removed without statistics, and
     * cardinality/fanout annotations may remove additional fields when the estimated access cardinality does
     * not increase.
     */
    static std::string projectBoundVariables(
            const Program& program, const QualifiedName& relName, const std::string& adornmentMarker);

    /** Returns the adorned version of a clause. */
    Own<Clause> adornClause(const Program& program, const Clause* clause, const std::string& adornmentMarker);
};

/**
 * Core section of the magic set transformer.
 * Creates all magic rules and relations based on the preceding adornment, and adds them into rules as needed.
 * Assumes that Normalisation, Labelling, and Adornment have all been performed.
 */
class MagicSetTransformer::MagicSetCoreTransformer : public Transformer {
public:
    std::string getName() const override {
        return "MagicSetCoreTransformer";
    }

private:
    MagicSetCoreTransformer* cloning() const override {
        return new MagicSetCoreTransformer();
    }

    bool transform(TranslationUnit& translationUnit) override;

    /** Gets a unique magic identifier for a given adorned relation name */
    static QualifiedName getMagicName(const QualifiedName& name);

    /** Checks if a given relation name is adorned */
    static bool isAdorned(const QualifiedName& name);

    /** Retrieves an adornment encoded in a given relation name */
    static std::string getAdornment(const QualifiedName& name);

    /** Get all potentially-binding equality constraints in a clause */
    static std::vector<const BinaryConstraint*> getBindingEqualityConstraints(const Clause* clause);

    /** Get the closure of the given set of variables under appearance in the given eq constraints */
    static void addRelevantVariables(
            std::set<std::string>& variables, const std::vector<const BinaryConstraint*> eqConstraints);

    /** Select the predecessor formulas that form the magic set for the target atom. */
    static std::vector<const Atom*> selectConstrainingAtoms(const Program& program, const Atom* atom,
            const Clause* clause, const Atom* headMagicAtom, const std::vector<const Atom*>& predecessors,
            const std::vector<const BinaryConstraint*> eqConstraints);

    /** Creates the magic atom associatd with the given (rel, adornment) pair */
    static Own<Atom> createMagicAtom(const Atom* atom);

    /** Creates the magic clause centred around the given magic atom */
    static Own<Clause> createMagicClause(const Atom* atom, const Atom* headMagicAtom,
            const std::vector<const Atom*>& constrainingAtoms,
            const std::vector<const BinaryConstraint*> eqConstraints);
};

}  // namespace souffle::ast::transform
