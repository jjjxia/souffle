/*
 * Souffle - A Datalog Compiler
 * Copyright (c) 2021, The Souffle Developers. All rights reserved
 * Licensed under the Universal Permissive License v 1.0 as shown at:
 * - https://opensource.org/licenses/UPL
 * - <souffle root>/licenses/SOUFFLE-UPL.txt
 */

/************************************************************************
 *
 * @file ast_transformers_test.cpp
 *
 * Tests souffle's AST transformers.
 *
 ***********************************************************************/

#include "tests/test.h"

#include "ast/Clause.h"
#include "ast/Node.h"
#include "ast/Program.h"
#include "ast/QualifiedName.h"
#include "ast/Relation.h"
#include "ast/TranslationUnit.h"
#include "ast/analysis/ClauseNormalisation.h"
#include "ast/transform/MagicSet.h"
#include "ast/transform/MinimiseProgram.h"
#include "ast/transform/RemoveRedundantRelations.h"
#include "ast/transform/RemoveRelationCopies.h"
#include "ast/transform/ResolveAliases.h"
#include "ast/utility/Utils.h"
#include "parser/ParserDriver.h"
#include "reports/DebugReport.h"
#include "reports/ErrorReport.h"
#include "souffle/utility/ContainerUtil.h"
#include "souffle/utility/FileUtil.h"
#include "souffle/utility/StringUtil.h"
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace souffle::ast::transform::test {
using namespace analysis;

QualifiedName qn(std::string_view s) {
    return QualifiedName::fromString(s);
}

bool approxEqual(double lhs, double rhs) {
    return std::abs(lhs - rhs) < 1.0e-9;
}

TEST(Transformers, MagicSetCostGraphIntersectionKeepsTighterBounds) {
    MagicSetCostGraph lhs;
    lhs.setColumnSize("X", 100);
    lhs.setColumnSize("Y", 1000);
    lhs.addDependency("X", "Y", 10);

    MagicSetCostGraph rhs;
    rhs.setColumnSize("X", 40);
    rhs.setColumnSize("Y", 1200);
    rhs.addDependency("X", "Y", 3);

    const auto result = MagicSetCostGraph::intersection(lhs, rhs);

    EXPECT_EQ(40, *result.getColumnSize("X"));
    EXPECT_EQ(1000, *result.getColumnSize("Y"));
    EXPECT_EQ(3, *result.getDependency("X", "Y"));
}

TEST(Transformers, MagicSetCostGraphUnionWeightsSharedDependencies) {
    MagicSetCostGraph lhs;
    lhs.setColumnSize("X", 100);
    lhs.setColumnSize("Y", 1000);
    lhs.addDependency("X", "Y", 10);

    MagicSetCostGraph rhs;
    rhs.setColumnSize("X", 10);
    rhs.setColumnSize("Y", 10);
    rhs.addDependency("X", "Y", 1);

    const auto result = MagicSetCostGraph::setUnion(lhs, rhs);

    EXPECT_EQ(110, *result.getColumnSize("X"));
    EXPECT_EQ(1010, *result.getColumnSize("Y"));
    EXPECT_TRUE(approxEqual((100.0 / 110.0) * 10 + (10.0 / 110.0), *result.getDependency("X", "Y")));
}

TEST(Transformers, MagicSetCostGraphProjectionPreservesTransitiveDependencies) {
    MagicSetCostGraph graph;
    graph.setColumnSize("X", 100);
    graph.setColumnSize("Y", 1000);
    graph.setColumnSize("Z", 2000);
    graph.addDependency("X", "Y", 10);
    graph.addDependency("Y", "Z", 2);

    const auto result = graph.project({"X", "Z"});

    EXPECT_TRUE(result.hasField("X"));
    EXPECT_TRUE(result.hasField("Z"));
    EXPECT_FALSE(result.hasField("Y"));
    EXPECT_EQ(20, *result.getDependency("X", "Z"));
}

TEST(Transformers, MagicSetCostGraphSelectionsConstrainColumns) {
    MagicSetCostGraph graph;
    graph.setColumnSize("X", 100);
    graph.setColumnSize("Y", 40);

    graph.selectFieldEquality("X", "Y");
    graph.selectConstantEquality("Y");

    EXPECT_EQ(40, *graph.getColumnSize("X"));
    EXPECT_EQ(1, *graph.getColumnSize("Y"));
    EXPECT_EQ(1, *graph.getDependency("X", "Y"));
    EXPECT_EQ(1, *graph.getDependency("Y", "X"));
}

TEST(Transformers, MagicSetCostGraphCartesianProductKeepsIndependentFields) {
    MagicSetCostGraph lhs;
    lhs.setColumnSize("X", 10);

    MagicSetCostGraph rhs;
    rhs.setColumnSize("Y", 20);

    const auto result = MagicSetCostGraph::cartesianProduct(lhs, rhs);

    EXPECT_EQ(10, *result.getColumnSize("X"));
    EXPECT_EQ(20, *result.getColumnSize("Y"));
    EXPECT_EQ(200, *result.estimateSize());
}

TEST(Transformers, MagicSetCostGraphCardinalityCapsRelationAlgebra) {
    MagicSetCostGraph lhs;
    lhs.setColumnSize("X", 100);
    lhs.setColumnSize("Y", 100);
    lhs.setCardinalityCap(40);

    MagicSetCostGraph rhs;
    rhs.setColumnSize("Y", 20);
    rhs.setColumnSize("Z", 20);
    rhs.setCardinalityCap(10);

    const auto intersection = MagicSetCostGraph::intersection(lhs, rhs);
    EXPECT_EQ(10, *intersection.getCardinalityCap());
    EXPECT_EQ(10, *intersection.estimateSize());

    const auto unionGraph = MagicSetCostGraph::setUnion(lhs, rhs);
    EXPECT_EQ(50, *unionGraph.getCardinalityCap());
    EXPECT_EQ(50, *unionGraph.estimateSize());

    const auto product = MagicSetCostGraph::cartesianProduct(lhs, rhs);
    EXPECT_EQ(400, *product.getCardinalityCap());
    EXPECT_EQ(400, *product.estimateSize());

    const auto projection = product.project({"X", "Z"});
    EXPECT_EQ(400, *projection.getCardinalityCap());
    EXPECT_EQ(400, *projection.estimateSize());
}

TEST(Transformers, MagicSetCostGraphConjunctionUsesSharedVariables) {
    MagicSetCostGraph lhs;
    lhs.setColumnSize("X", 100);
    lhs.setColumnSize("Y", 50);
    lhs.setCardinalityCap(200);

    MagicSetCostGraph rhs;
    rhs.setColumnSize("Y", 10);
    rhs.setColumnSize("Z", 80);
    rhs.setCardinalityCap(100);

    const auto body = MagicSetCostGraph::conjunction(lhs, rhs);

    EXPECT_EQ(10, *body.getColumnSize("Y"));
    EXPECT_EQ(20000, *body.getCardinalityCap());
    EXPECT_EQ(20000, *body.estimateSize());
    EXPECT_EQ(1000, *body.project({"X", "Y"}).estimateSize());
}

TEST(Transformers, MagicSetCostGraphWideningBoundsGrowingSummaries) {
    MagicSetCostGraph previous;
    previous.setColumnSize("X", 10);
    previous.setColumnSize("Y", 20);
    previous.addDependency("X", "Y", 2);
    previous.setCardinalityCap(30);

    MagicSetCostGraph next;
    next.setColumnSize("X", 100);
    next.setColumnSize("Y", 10);
    next.addDependency("X", "Y", 5);
    next.setCardinalityCap(300);

    const auto widened = MagicSetCostGraph::widen(previous, next, 128);

    EXPECT_EQ(128, *widened.getColumnSize("X"));
    EXPECT_EQ(10, *widened.getColumnSize("Y"));
    EXPECT_EQ(128, *widened.getDependency("X", "Y"));
    EXPECT_EQ(128, *widened.getCardinalityCap());
}

TEST(Transformers, MagicSetCostGraphRenameFieldsInstantiatesRelationSummaries) {
    MagicSetCostGraph graph;
    graph.setColumnSize("0", 100);
    graph.setColumnSize("1", 20);
    graph.addDependency("0", "1", 2);
    graph.setCardinalityCap(50);

    const auto renamed = graph.renameFields({{"0", "X"}, {"1", "Y"}});

    EXPECT_TRUE(renamed.hasField("X"));
    EXPECT_TRUE(renamed.hasField("Y"));
    EXPECT_FALSE(renamed.hasField("0"));
    EXPECT_FALSE(renamed.hasField("1"));
    EXPECT_EQ(100, *renamed.getColumnSize("X"));
    EXPECT_EQ(20, *renamed.getColumnSize("Y"));
    EXPECT_EQ(2, *renamed.getDependency("X", "Y"));
    EXPECT_EQ(50, *renamed.getCardinalityCap());

    const auto merged = graph.renameFields({{"0", "X"}, {"1", "X"}});
    EXPECT_EQ(20, *merged.getColumnSize("X"));
    EXPECT_FALSE(merged.getDependency("X", "X").has_value());
}

TEST(Transformers, MagicSetCostGraphApproximateEqualityComparesSummaries) {
    MagicSetCostGraph lhs;
    lhs.setColumnSize("X", 100);
    lhs.addDependency("X", "Y", 2);
    lhs.setCardinalityCap(200);

    MagicSetCostGraph rhs;
    rhs.setColumnSize("X", 100);
    rhs.addDependency("X", "Y", 2);
    rhs.setCardinalityCap(200);

    EXPECT_TRUE(lhs.approximatelyEquals(rhs));

    rhs.setColumnSize("X", 101);
    EXPECT_FALSE(lhs.approximatelyEquals(rhs));
}

TEST(Transformers, GroundTermPropagation) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    // load some test program
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .type D <: symbol
                .decl p(a:D,b:D)

                p(a,b) :- p(x,y), r = [x,y], s = r, s = [w,v], [w,v] = [a,b].
            )",
            errorReport, debugReport);

    Program& program = tu->getProgram();

    // check types in clauses
    auto* a = program.getClauses(qn("p"))[0];

    EXPECT_EQ("p(a,b) :- \n   p(x,y),\n   r = [x,y],\n   s = r,\n   s = [w,v],\n   [w,v] = [a,b].",
            toString(*a));

    Own<Clause> res = ResolveAliasesTransformer::resolveAliases(*a);
    Own<Clause> cleaned = ResolveAliasesTransformer::removeTrivialEquality(*res);

    EXPECT_EQ(
            "p(x,y) :- \n   p(x,y),\n   [x,y] = [x,y],\n   [x,y] = [x,y],\n   [x,y] = [x,y],\n   [x,y] = "
            "[x,y].",
            toString(*res));
    EXPECT_EQ("p(x,y) :- \n   p(x,y).", toString(*cleaned));
}

TEST(Transformers, GroundTermPropagation2) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    // load some test program
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
               .type D <: symbol
               .decl p(a:D,b:D)

               p(a,b) :- p(x,y), x = y, x = a, y = b.
           )",
            errorReport, debugReport);

    Program& program = tu->getProgram();

    // check types in clauses
    auto* a = program.getClauses(qn("p"))[0];

    EXPECT_EQ("p(a,b) :- \n   p(x,y),\n   x = y,\n   x = a,\n   y = b.", toString(*a));

    Own<Clause> res = ResolveAliasesTransformer::resolveAliases(*a);
    Own<Clause> cleaned = ResolveAliasesTransformer::removeTrivialEquality(*res);

    EXPECT_EQ("p(x,x) :- \n   p(x,x),\n   x = x,\n   x = x,\n   x = x.", toString(*res));
    EXPECT_EQ("p(x,x) :- \n   p(x,x).", toString(*cleaned));
}

TEST(Transformers, ResolveGroundedAliases) {
    // load some test program
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .type D <: symbol
                .decl p(a:D,b:D)

                p(a,b) :- p(x,y), r = [x,y], s = r, s = [w,v], [w,v] = [a,b].
            )",
            errorReport, debugReport);

    Program& program = tu->getProgram();

    EXPECT_EQ("p(a,b) :- \n   p(x,y),\n   r = [x,y],\n   s = r,\n   s = [w,v],\n   [w,v] = [a,b].",
            toString(*program.getClauses(qn("p"))[0]));

    mk<ResolveAliasesTransformer>()->apply(*tu);

    EXPECT_EQ("p(x,y) :- \n   p(x,y).", toString(*program.getClauses(qn("p"))[0]));
}

TEST(Transformers, ResolveAliasesWithTermsInAtoms) {
    // load some test program
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .type D <: symbol
                .decl p(a:D,b:D)

                p(x,c) :- p(x,b), p(b,c), c = b+1, x=c+2.
            )",
            errorReport, debugReport);

    Program& program = tu->getProgram();

    EXPECT_EQ("p(x,c) :- \n   p(x,b),\n   p(b,c),\n   c = (b+1),\n   x = (c+2).",
            toString(*program.getClauses(qn("p"))[0]));

    mk<ResolveAliasesTransformer>()->apply(*tu);

    EXPECT_EQ("p(x,c) :- \n   p(x,b),\n   p(b,c),\n   c = (b+1),\n   x = (c+2).",
            toString(*program.getClauses(qn("p"))[0]));
}

/**
 * Test that copies of relations are removed by RemoveRelationCopiesTransformer
 *
 * A(1, 2).
 * B(x, y) :- A(x, y).
 * C(x, y) :- B(x, y).
 * D(x, y) :- C(x, y).
 *
 * -> D(x, y) :- A(x, y).
 *
 *  B and C can be removed
 *
 */

TEST(Transformers, RemoveRelationCopies) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    // load some test program
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .type D = number
                .decl a(a:D,b:D)
                .decl b(a:D,b:D)
                .decl c(a:D,b:D)
                .decl d(a:D,b:D)

                a(1,2).
                b(x,y) :- a(x,y).
                c(x,y) :- b(x,y).

                d(x,y) :- b(x,y), c(y,x).

            )",
            errorReport, debugReport);

    Program& program = tu->getProgram();

    EXPECT_EQ(4, program.getRelations().size());

    RemoveRelationCopiesTransformer::removeRelationCopies(*tu);

    EXPECT_EQ(2, program.getRelations().size());
}

/**
 * Test that copies of relations are removed by RemoveRelationCopiesTransformer
 *
 * A(1, 2).
 * B(x, y) :- A(x, y).
 * C(x, y) :- B(x, y).
 * D(x, y) :- C(x, y).
 * .output C
 *
 * -> C(x, y) :- A(x, y).
 * -> D(x, y) :- C(x, y).
 *
 *  B can be removed, but not C as C is output
 *
 */
TEST(Transformers, RemoveRelationCopiesOutput) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    // load some test program
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .type D = number
                .decl a(a:D,b:D)
                .decl b(a:D,b:D)
                .decl c(a:D,b:D)
                .output c
                .decl d(a:D,b:D)

                a(1,2).
                b(x,y) :- a(x,y).
                c(x,y) :- b(x,y).

                d(x,y) :- b(x,y), c(y,x).

            )",
            errorReport, debugReport);

    Program& program = tu->getProgram();

    EXPECT_EQ(4, program.getRelations().size());

    RemoveRelationCopiesTransformer::removeRelationCopies(*tu);

    EXPECT_EQ(3, program.getRelations().size());
}

/**
 * Test the equivalence (or lack of equivalence) of clauses using the MinimiseProgramTransfomer.
 */
TEST(Transformers, CheckClausalEquivalence) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);

    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl A(x:number, y:number)
                .decl B(x:number)
                .decl C(x:number)

                A(0,0).
                A(0,0).
                A(0,1).

                B(1).

                C(z) :- A(z,y), A(z,x), x != 3, x < y, !B(x), y > 3, B(y).
                C(r) :- A(r,y), A(r,x), x != 3, x < y, !B(y), y > 3, B(y), B(x), x < y.
                C(x) :- A(x,a), a != 3, !B(a), A(x,b), b > 3, B(c), a < b, c = b.
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();

    // Resolve aliases to remove trivial equalities
    mk<ResolveAliasesTransformer>()->apply(*tu);
    auto aClauses = program.getClauses(qn("A"));
    auto bClauses = program.getClauses(qn("B"));
    auto cClauses = program.getClauses(qn("C"));

    EXPECT_EQ(3, aClauses.size());
    EXPECT_EQ("A(0,0).", toString(*aClauses[0]));
    EXPECT_EQ("A(0,0).", toString(*aClauses[1]));
    EXPECT_EQ("A(0,1).", toString(*aClauses[2]));

    EXPECT_EQ(1, bClauses.size());
    EXPECT_EQ("B(1).", toString(*bClauses[0]));

    EXPECT_EQ(3, cClauses.size());
    EXPECT_EQ("C(z) :- \n   A(z,y),\n   A(z,x),\n   x != 3,\n   x < y,\n   !B(x),\n   y > 3,\n   B(y).",
            toString(*cClauses[0]));
    EXPECT_EQ(
            "C(r) :- \n   A(r,y),\n   A(r,x),\n   x != 3,\n   x < y,\n   !B(y),\n   y > 3,\n   B(y),\n   "
            "B(x).",
            toString(*cClauses[1]));
    EXPECT_EQ("C(x) :- \n   A(x,a),\n   a != 3,\n   !B(a),\n   A(x,c),\n   c > 3,\n   B(c),\n   a < c.",
            toString(*cClauses[2]));

    // Check equivalence of these clauses
    // -- A
    const auto normA0 = NormalisedClause(aClauses[0]);
    const auto normA1 = NormalisedClause(aClauses[1]);
    const auto normA2 = NormalisedClause(aClauses[2]);
    EXPECT_TRUE(MinimiseProgramTransformer::areBijectivelyEquivalent(normA0, normA1));
    EXPECT_TRUE(MinimiseProgramTransformer::areBijectivelyEquivalent(normA1, normA0));
    EXPECT_FALSE(MinimiseProgramTransformer::areBijectivelyEquivalent(normA1, normA2));
    EXPECT_FALSE(MinimiseProgramTransformer::areBijectivelyEquivalent(normA0, normA2));

    // -- C
    const auto normC0 = NormalisedClause(cClauses[0]);
    const auto normC1 = NormalisedClause(cClauses[1]);
    const auto normC2 = NormalisedClause(cClauses[2]);
    EXPECT_TRUE(MinimiseProgramTransformer::areBijectivelyEquivalent(normC0, normC2));
    EXPECT_FALSE(MinimiseProgramTransformer::areBijectivelyEquivalent(normC0, normC1));
    EXPECT_FALSE(MinimiseProgramTransformer::areBijectivelyEquivalent(normC2, normC1));

    // Make sure equivalent (and only equivalent) clauses are removed by the minimiser
    mk<MinimiseProgramTransformer>()->apply(*tu);
    auto&& aMinClauses = program.getClauses(qn("A"));
    auto&& bMinClauses = program.getClauses(qn("B"));
    auto&& cMinClauses = program.getClauses(qn("C"));

    EXPECT_EQ(2, aMinClauses.size());
    EXPECT_EQ("A(0,0).", toString(*aMinClauses[0]));
    EXPECT_EQ("A(0,1).", toString(*aMinClauses[1]));

    EXPECT_EQ(1, bMinClauses.size());
    EXPECT_EQ("B(1).", toString(*bMinClauses[0]));

    EXPECT_EQ(2, cMinClauses.size());
    EXPECT_EQ("C(z) :- \n   A(z,y),\n   A(z,x),\n   x != 3,\n   x < y,\n   !B(x),\n   y > 3,\n   B(y).",
            toString(*cMinClauses[0]));
    EXPECT_EQ(
            "C(r) :- \n   A(r,y),\n   A(r,x),\n   x != 3,\n   x < y,\n   !B(y),\n   y > 3,\n   B(y),\n   "
            "B(x).",
            toString(*cMinClauses[1]));
}

/**
 * Test the equivalence (or lack of equivalence) of aggregators using the MinimiseProgramTransfomer.
 */
TEST(Transformers, CheckAggregatorEquivalence) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);

    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl A,B,C,D(X:number) input
                // first and second are equivalent
                D(X) :-
                    B(X),
                    X < max Y : { C(Y), B(Y), Y < 2 },
                    A(Z),
                    Z = sum A : { C(A), B(A), A > count : { A(M), C(M) } }.

                D(V) :-
                    B(V),
                    A(W),
                    W = sum test1 : { C(test1), B(test1), test1 > count : { C(X), A(X) } },
                    V < max test2 : { C(test2), B(test2), test2 < 2 }.

                // third not equivalent
                D(V) :-
                    B(V),
                    A(W),
                    W = min test1 : { C(test1), B(test1), test1 > count : { C(X), A(X) } },
                    V < max test2 : { C(test2), B(test2), test2 < 2 }.

                .output D()
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    mk<MinimiseProgramTransformer>()->apply(*tu);

    // A, B, C, D should still be the relations
    EXPECT_EQ(4, program.getRelations().size());
    EXPECT_NE(nullptr, program.getRelation(qn("A")));
    EXPECT_NE(nullptr, program.getRelation(qn("B")));
    EXPECT_NE(nullptr, program.getRelation(qn("C")));
    EXPECT_NE(nullptr, program.getRelation(qn("D")));

    // D should now only have the two clauses non-equivalent clauses
    auto&& dClauses = program.getClauses(qn("D"));
    EXPECT_EQ(2, dClauses.size());
    EXPECT_EQ(
            "D(X) :- \n   B(X),\n   X < max Y : { C(Y),B(Y),Y < 2 },\n   A(Z),\n   Z = sum A : { C(A),B(A),A "
            "> count : { A(M),C(M) } }.",
            toString(*dClauses[0]));
    EXPECT_EQ(
            "D(V) :- \n   B(V),\n   A(W),\n   W = min test1 : { C(test1),B(test1),test1 > count : { "
            "C(X),A(X) } },\n   V < max test2 : { C(test2),B(test2),test2 < 2 }.",
            toString(*dClauses[1]));
}

/**
 * Test the removal of redundancies within clauses using the MinimiseProgramTransformer.
 *
 * In particular, the removal of:
 *      - intraclausal literals equivalent to another literal in the body
 *          e.g. a(x) :- b(x), b(x), c(x). --> a(x) :- b(x), c(x).
 *      - clauses that are only trivially satisfiable
 *          e.g. a(x) :- a(x), x != 0. is only true if a(x) is already true
 */
TEST(Transformers, RemoveClauseRedundancies) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);

    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl a,b,c(X:number)
                a(0).
                b(1).
                c(X) :- b(X).

                a(X) :- b(X), c(X).
                a(X) :- a(X).
                a(X) :- a(X), X != 1.

                q(X) :- a(X).

                .decl q(X:number)
                .output q()
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    // Invoking the `RemoveRelationCopiesTransformer` should not create redundancy.
    // In particular: Replacing relation `c` with `b` should not create a clause
    // `b(x) :- b(x)` from `c(x) :- b(x)`.
    mk<RemoveRelationCopiesTransformer>()->apply(*tu);
    EXPECT_EQ(nullptr, program.getRelation(qn("c")));
    auto&& bIntermediateClauses = program.getClauses(qn("b"));
    EXPECT_EQ(1, bIntermediateClauses.size());
    EXPECT_EQ("b(1).", toString(*bIntermediateClauses[0]));

    // Attempt to minimise the program
    mk<MinimiseProgramTransformer>()->apply(*tu);
    EXPECT_EQ(3, program.getRelations().size());

    auto&& aClauses = program.getClauses(qn("a"));
    EXPECT_EQ(2, aClauses.size());
    EXPECT_EQ("a(0).", toString(*aClauses[0]));
    EXPECT_EQ("a(X) :- \n   b(X).", toString(*aClauses[1]));

    auto&& bClauses = program.getClauses(qn("b"));
    EXPECT_EQ(1, bClauses.size());
    EXPECT_EQ("b(1).", toString(*bClauses[0]));

    auto&& qClauses = program.getClauses(qn("q"));
    EXPECT_EQ(1, qClauses.size());
    EXPECT_EQ("q(X) :- \n   a(X).", toString(*qClauses[0]));
}

TEST(Transformers, MagicSetSipsPlanPreservesLeftPrefix) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl A(X:number)
                .decl B(Y:number, Z:number)
                .decl C(Z:number, W:number)
                .decl R(X:number, W:number)

                R(X, W) :- A(X), X = Y, B(Y, Z), C(Z, W).
            )",
            errorReport, debugReport);

    const auto* clause = tu->getProgram().getClauses(qn("R"))[0];
    const MagicSetSipsPlan plan(*clause);
    const auto& steps = plan.getSteps();

    EXPECT_EQ(4, plan.getOrderedLiterals().size());
    ASSERT_TRUE(steps.size() == 3);

    EXPECT_EQ("A(X)", toString(*steps[0].atom));
    EXPECT_TRUE(steps[0].predecessors.empty());

    EXPECT_EQ("B(Y,Z)", toString(*steps[1].atom));
    ASSERT_TRUE(steps[1].predecessors.size() == 1);
    EXPECT_EQ("A(X)", toString(*steps[1].predecessors[0]));

    EXPECT_EQ("C(Z,W)", toString(*steps[2].atom));
    ASSERT_TRUE(steps[2].predecessors.size() == 2);
    EXPECT_EQ("A(X)", toString(*steps[2].predecessors[0]));
    EXPECT_EQ("B(Y,Z)", toString(*steps[2].predecessors[1]));
    EXPECT_TRUE(contains(steps[2].passedVariables, std::string("Z")));
}

TEST(Transformers, MagicSetSipsPlanRecordsHeadPassedVariables) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Small(Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)

                R(X, Z) :- Small(Z), Big(X, Z).
            )",
            errorReport, debugReport);

    const auto* clause = tu->getProgram().getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createFromClauseOrder(*clause, "bf");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Small(Z)", toString(*steps[0].atom));
    EXPECT_TRUE(steps[0].passedVariables.empty());

    EXPECT_EQ("Big(X,Z)", toString(*steps[1].atom));
    EXPECT_TRUE(contains(steps[1].passedVariables, std::string("X")));
    EXPECT_TRUE(contains(steps[1].passedVariables, std::string("Z")));
}

TEST(Transformers, MagicSetSipsPlanPrefersBoundAtoms) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Small(Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)

                R(X, Z) :- Small(Z), Big(X, Z).
            )",
            errorReport, debugReport);

    const auto* clause = tu->getProgram().getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createBindingAware(*clause, "bf");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Big(X,Z)", toString(*steps[0].atom));
    EXPECT_EQ("Small(Z)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetSipsPlanUsesKnownFactCardinality) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Large(X:number)
                .decl Tiny(X:number)
                .decl R(X:number)

                Large(1).
                Large(2).
                Large(3).
                Tiny(1).
                R(X) :- Large(X), Tiny(X).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "f");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Tiny(X)", toString(*steps[0].atom));
    EXPECT_EQ("Large(X)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetSipsPlanUsesAnnotatedCardinality) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Large=100,Tiny=1"

                .decl Large(X:number)
                .decl Tiny(X:number)
                .decl R(X:number)

                R(X) :- Large(X), Tiny(X).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "f");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Tiny(X)", toString(*steps[0].atom));
    EXPECT_EQ("Large(X)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetCostModelUsesProfileCardinalityForCopiedRelations) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Base(X:number)
            )",
            errorReport, debugReport);

    const MagicSetSipsCostModel costModel(tu->getProgram(), {{"Base", 100}});

    EXPECT_EQ(std::optional<double>(100), costModel.estimateCardinality(qn("Base.{b}")));
    EXPECT_EQ(std::optional<double>(100), costModel.estimateCardinality(qn("@poscopy_1.Base.{b}")));
    EXPECT_EQ(std::optional<double>(100), costModel.estimateCardinality(qn("@neglabel.Base")));
    EXPECT_EQ(std::nullopt, costModel.estimateCardinality(qn("@magic.Base.{b}")));
}

TEST(Transformers, MagicSetCostModelDoesNotApplySourceAnnotationsToMagicRelations) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Base=100"

                .decl Base(X:number)
            )",
            errorReport, debugReport);

    const MagicSetSipsCostModel costModel(tu->getProgram());

    EXPECT_EQ(std::optional<double>(100), costModel.estimateCardinality(qn("Base.{b}")));
    EXPECT_EQ(std::optional<double>(100), costModel.estimateCardinality(qn("@poscopy_1.Base.{b}")));
    EXPECT_EQ(std::optional<double>(100), costModel.estimateCardinality(qn("@neglabel.Base")));
    EXPECT_EQ(std::nullopt, costModel.estimateCardinality(qn("@magic.Base.{b}")));
}

TEST(Transformers, MagicSetSipsPlanUsesAnnotatedFanout) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-fanout" "Expensive:0=100,Cheap:0=2"

                .decl Expensive(X:number, A:number)
                .decl Cheap(X:number, B:number)
                .decl R(X:number, A:number, B:number)

                R(X, A, B) :- Expensive(X, A), Cheap(X, B).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "bff");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Cheap(X,B)", toString(*steps[0].atom));
    EXPECT_EQ("Expensive(X,A)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetSipsPlanUsesAnnotatedDistinctValues) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Expensive=100,Cheap=100"
                .pragma "magic-distinct" "Expensive:0=1,Cheap:0=50"

                .decl Expensive(X:number, A:number)
                .decl Cheap(X:number, B:number)
                .decl R(X:number, A:number, B:number)

                R(X, A, B) :- Expensive(X, A), Cheap(X, B).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "bff");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Cheap(X,B)", toString(*steps[0].atom));
    EXPECT_EQ("Expensive(X,A)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetSipsPlanUsesGraphFanoutFromRules) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Edge(X:number, A:number)
                .decl Label(X:number, B:number)
                .decl Expensive(X:number, A:number)
                .decl Cheap(X:number, B:number)
                .decl R(X:number, A:number, B:number)

                Edge(1, 10).
                Edge(1, 11).
                Edge(1, 12).
                Edge(1, 13).
                Label(1, 20).

                Expensive(X, A) :- Edge(X, A).
                Cheap(X, B) :- Label(X, B).
                R(X, A, B) :- Expensive(X, A), Cheap(X, B).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "bff");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Cheap(X,B)", toString(*steps[0].atom));
    EXPECT_EQ("Expensive(X,A)", toString(*steps[1].atom));
    EXPECT_TRUE(contains(steps[0].passedVariables, std::string("X")));
}

TEST(Transformers, MagicSetSipsPlanUsesInputFactFileStatistics) {
    TempFileStream edgeFacts;
    edgeFacts << "1\t10\n";
    edgeFacts << "1\t11\n";
    edgeFacts << "1\t12\n";
    edgeFacts << "1\t13\n";
    edgeFacts.flush();

    TempFileStream labelFacts;
    labelFacts << "1\t20\n";
    labelFacts.flush();

    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Edge(X:number, A:number)
                .decl Label(X:number, B:number)
                .decl Expensive(X:number, A:number)
                .decl Cheap(X:number, B:number)
                .decl R(X:number, A:number, B:number)

                .input Edge(IO="file", filename=")" +
                    edgeFacts.getFileName() +
                    R"(")
                .input Label(IO="file", filename=")" +
                    labelFacts.getFileName() +
                    R"(")

                Expensive(X, A) :- Edge(X, A).
                Cheap(X, B) :- Label(X, B).
                R(X, A, B) :- Expensive(X, A), Cheap(X, B).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "bff");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Cheap(X,B)", toString(*steps[0].atom));
    EXPECT_EQ("Expensive(X,A)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetSipsPlanUsesEqualityBindings) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Small(Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)

                R(X, Z) :- Small(Z), X = 1, Big(X, Z).
            )",
            errorReport, debugReport);

    const auto& program = tu->getProgram();
    const auto* clause = program.getClauses(qn("R"))[0];
    const auto plan = MagicSetSipsPlan::createCostAware(program, *clause, "ff");
    const auto& steps = plan.getSteps();

    ASSERT_TRUE(steps.size() == 2);
    EXPECT_EQ("Big(X,Z)", toString(*steps[0].atom));
    EXPECT_EQ("Small(Z)", toString(*steps[1].atom));
}

TEST(Transformers, MagicSetIncludesEqualityBindingsInDemandRule) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Small(Z:number)
                .decl BigSource(X:number, Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                Small(2).
                .input BigSource
                Big(X, Z) :- BigSource(X, Z).
                R(X, Z) :- Small(Z), X = 1, Big(X, Z).
                Query(Z) :- R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();
    const auto magicBigClauses = program.getClauses(qn("@magic.Big.{bf}"));

    ASSERT_TRUE(magicBigClauses.size() == 1);
    EXPECT_EQ("@magic.Big.{bf}(X) :- \n   @magic.R.{ff}(),\n   X = 1.", toString(*magicBigClauses[0]));
}

TEST(Transformers, MagicSetIncludesReversedEqualityBindingsInDemandRule) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Small(Z:number)
                .decl BigSource(X:number, Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                Small(2).
                .input BigSource
                Big(X, Z) :- BigSource(X, Z).
                R(X, Z) :- Small(Z), 1 = X, Big(X, Z).
                Query(Z) :- R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();
    const auto magicBigClauses = program.getClauses(qn("@magic.Big.{bf}"));

    ASSERT_TRUE(magicBigClauses.size() == 1);
    EXPECT_EQ("@magic.Big.{bf}(X) :- \n   @magic.R.{ff}(),\n   @abdul0 = X,\n   @abdul0 = 1.",
            toString(*magicBigClauses[0]));
}

TEST(Transformers, MagicSetUsesRightSideEqualityBindingsInDemandRule) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Demand(X:number)
                .decl BigSource(X:number, Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                Demand(1).
                .input BigSource
                Big(X, Z) :- BigSource(X, Z).
                R(X, Z) :- Big(X, Z), Z = 2.
                Query(Z) :- Demand(X), R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();
    const auto magicBigClauses = program.getClauses(qn("@magic.Big.{bb}"));

    ASSERT_TRUE(magicBigClauses.size() == 1);
    EXPECT_EQ("@magic.Big.{bb}(X,Z) :- \n   @magic.R.{bf}(X),\n   Z = 2.", toString(*magicBigClauses[0]));
}

TEST(Transformers, MagicSetAvoidsCartesianDemandForPartiallyBoundAtom) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Demand(X:number)
                .decl Small(Z:number)
                .decl Edge(X:number, Z:number)
                .decl Big(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                Demand(1).
                Small(2).
                .input Edge
                Big(X, Z) :- Edge(X, Z).
                R(X, Z) :- Small(Z), Big(X, Z).
                Query(Z) :- Demand(X), R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Big.{bf}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Big.{bb}")));
}

TEST(Transformers, MagicSetAvoidsCartesianDemandForInitiallyFreeRule) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Candidate(X:number)
                .decl Source(A:number, B:number, X:number)
                .decl Mul(A:number, B:number, X:number)
                .decl Prod(X:number)
                .decl Query(X:number)

                Candidate(1).
                Candidate(2).
                .input Source
                Mul(A, B, X) :- Source(A, B, X).
                Prod(X) :- Candidate(A), Candidate(B), Mul(A, B, X).
                Query(X) :- Prod(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Mul.{bff}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Mul.{bbf}")));
    const auto magicMulClauses = program.getClauses(qn("@magic.Mul.{bff}"));
    ASSERT_TRUE(magicMulClauses.size() == 1);
    EXPECT_EQ("@magic.Mul.{bff}(A) :- \n   @magic.Prod.{f}(),\n   Candidate(A).",
            toString(*magicMulClauses[0]));
}

TEST(Transformers, MagicSetOmitsProvablyRedundantFactPredecessors) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Noise(N:number)
                .decl Source(X:number)
                .decl TargetSource(X:number)
                .decl Target(X:number)
                .decl R(X:number)
                .decl Query(X:number)

                Noise(0).
                Source(1).
                .input TargetSource
                Target(X) :- TargetSource(X).
                R(X) :- Noise(N), Source(X), Target(X).
                Query(X) :- R(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto magicTargetClauses = tu->getProgram().getClauses(qn("@magic.Target.{b}"));

    ASSERT_TRUE(magicTargetClauses.size() == 1);
    EXPECT_EQ(
            "@magic.Target.{b}(X) :- \n   @magic.R.{f}(),\n   Source(X).", toString(*magicTargetClauses[0]));
}

TEST(Transformers, MagicSetOmitsPredecessorsThatDoNotImproveTargetEstimate) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"
                .pragma "magic-cardinality" "Noise=1,Target=10"
                .pragma "magic-fanout" "Target:0=2"

                .decl Source(X:number)
                .decl NoiseSource(N:number)
                .decl Noise(N:number)
                .decl TargetSource(X:number, Z:number)
                .decl Target(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                Source(1).
                NoiseSource(0).
                .input TargetSource
                Noise(N) :- NoiseSource(N).
                Target(X, Z) :- TargetSource(X, Z).
                R(X, Z) :- Source(X), Noise(N), Target(X, Z).
                Query(Z) :- R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto magicTargetClauses = tu->getProgram().getClauses(qn("@magic.Target.{bf}"));

    ASSERT_TRUE(magicTargetClauses.size() == 1);
    EXPECT_EQ("@magic.Target.{bf}(X) :- \n   @magic.R.{ff}(),\n   Source(X).",
            toString(*magicTargetClauses[0]));
}

TEST(Transformers, MagicSetRetainsStrongBindingPredecessorsForFunctorDemand) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Seed(X:number)
                .decl Valid(X:number)
                .decl Gen(X:number)
                .decl Query()

                Seed(2).
                Valid(1).
                Gen(X) :- Seed(X).
                Gen(X) :- Gen(X + 1), Valid(X).
                Query() :- Gen(0).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto magicGenClauses = tu->getProgram().getClauses(qn("@magic.Gen.{b}"));

    ASSERT_TRUE(magicGenClauses.size() == 2);
    EXPECT_EQ(
            "@magic.Gen.{b}(@abdul1) :- \n   @magic.Gen.{b}(X),\n   Valid(X),\n   @abdul0 = "
            "1,\n   @abdul1 = (X+@abdul0).",
            toString(*magicGenClauses[0]));
}

TEST(Transformers, MagicSetFallsBackWhenStatisticsShowNoBenefit) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Base=2,R=2"

                .decl Base(X:number)
                .decl R(X:number)
                .decl Query(X:number)

                Base(1).
                Base(2).
                R(X) :- Base(X).
                Query(X) :- R(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("R")));
    EXPECT_EQ(nullptr, program.getRelation(qn("R.{f}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@magic.R.{f}")));
}

TEST(Transformers, MagicSetCostFallbackUsesFanoutStatistics) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-fanout" "Base:0=1"

                .decl Base(X:number)
                .decl R(X:number)
                .decl Query(X:number)

                Base(1).
                Base(2).
                R(X) :- Base(X).
                Query(X) :- R(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("R")));
    EXPECT_EQ(nullptr, program.getRelation(qn("R.{f}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@magic.R.{f}")));
}

TEST(Transformers, MagicSetCostFallbackCanBeDisabled) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"
                .pragma "magic-cardinality" "Base=2,R=2"

                .decl Base(X:number)
                .decl R(X:number)
                .decl Query(X:number)

                Base(1).
                Base(2).
                R(X) :- Base(X).
                Query(X) :- R(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_EQ(nullptr, program.getRelation(qn("R")));
    EXPECT_NE(nullptr, program.getRelation(qn("R.{f}")));
    EXPECT_NE(nullptr, program.getRelation(qn("@magic.R.{f}")));
}

TEST(Transformers, MagicSetFallsBackWhenSourcePlanCannotBeEstimated) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Unrelated=1"

                .decl Base(X:number)
                .decl R(X:number)
                .decl Query(X:number)

                .input Base
                R(X) :- Base(X).
                Query(X) :- R(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("R")));
    EXPECT_EQ(nullptr, program.getRelation(qn("R.{f}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@magic.R.{f}")));
}

TEST(Transformers, MagicSetKeepsPlanWhenStatisticsShowBenefit) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Demand=1,Edge=100,R=100"
                .pragma "magic-fanout" "Edge:0=1"

                .decl Demand(X:number)
                .decl Edge(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                R(X, Z) :- Edge(X, Z).
                Query(Z) :- Demand(X), R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("R.{bf}")));
    EXPECT_NE(nullptr, program.getRelation(qn("@magic.R.{bf}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("R")));
}

TEST(Transformers, MagicSetKeepsPlanWhenFactsShowBoundAccessBenefit) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Demand(X:number)
                .decl Edge(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                Demand(1).
                Edge(1, 1).
                Edge(2, 2).
                Edge(3, 3).
                Edge(4, 4).
                Edge(5, 5).
                Edge(6, 6).

                R(X, Z) :- Edge(X, Z).
                Query(Z) :- Demand(X), R(X, Z).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("R.{bf}")));
    EXPECT_NE(nullptr, program.getRelation(qn("@magic.R.{bf}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("R")));
}

TEST(Transformers, MagicSetKeepsPlanWhenConstantEqualityBoundsDemandField) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "Demand=1,Edge=100,R=100"

                .decl Demand(X:number)
                .decl Edge(X:number, Z:number)
                .decl R(X:number, Z:number)
                .decl Query(Z:number)

                R(X, Z) :- Edge(X, Z).
                Query(Z) :- Demand(X), R(X, Z), Z = 1.
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("R.{bb}")));
    EXPECT_NE(nullptr, program.getRelation(qn("@magic.R.{bb}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("R")));
}

TEST(Transformers, MagicSetFallsBackWhenRecursiveDemandPlanCannotBeEstimated) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cardinality" "nat=11,succ=10,add=11,mul=11,candidate=9,prod=5,prime=4"

                .decl nat(x:number)
                .decl prime(x:number)
                .decl succ(a:number, b:number)
                .decl add(a:number, b:number, r:number)
                .decl mul(a:number, b:number, r:number)
                .decl candidate(x:number)
                .decl prod(x:number)

                nat(0).
                nat(x + 1) :- nat(x), x < 10.
                succ(a, b) :- nat(a), nat(b), b = a + 1.
                add(a, 0, a) :- nat(a).
                add(a, b, r) :- succ(pb, b), add(a, pb, pr), succ(pr, r).
                mul(a, 0, 0) :- nat(a).
                mul(a, b, r) :- succ(pb, b), mul(a, pb, pr), add(a, pr, r).
                candidate(x) :- nat(x), x != 0, x != 1.
                prod(x) :- candidate(a), candidate(b), mul(a, b, x).
                prime(x) :- candidate(x), !prod(x).

                .output prime
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("mul")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@magic.@poscopy_1.mul.{bff}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@neglabel.prod")));
}

TEST(Transformers, MagicSetFallsBackForUnannotatedPrimeStyleProgram) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl nat(x:number)
                .decl prime(x:number)
                .decl succ(a:number, b:number)
                .decl add(a:number, b:number, r:number)
                .decl mul(a:number, b:number, r:number)
                .decl candidate(x:number)
                .decl prod(x:number)

                nat(0).
                nat(x + 1) :- nat(x), x < 10.
                succ(a, b) :- nat(a), nat(b), b = a + 1.
                add(a, 0, a) :- nat(a).
                add(a, b, r) :- succ(pb, b), add(a, pb, pr), succ(pr, r).
                mul(a, 0, 0) :- nat(a).
                mul(a, b, r) :- succ(pb, b), mul(a, pb, pr), add(a, pr, r).
                candidate(x) :- nat(x), x != 0, x != 1.
                prod(x) :- candidate(a), candidate(b), mul(a, b, x).
                prime(x) :- candidate(x), !prod(x).

                .output prime
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("mul")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@magic.@poscopy_1.mul.{bff}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("@neglabel.prod")));
}

TEST(Transformers, MagicSetRetainsPredecessorsConnectedByEquality) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl Source(X:number)
                .decl TargetSource(Y:number)
                .decl Target(Y:number)
                .decl R(Y:number)
                .decl Query(Y:number)

                Source(1).
                .input TargetSource
                Target(Y) :- TargetSource(Y).
                R(Y) :- Source(X), Target(Y), X = Y.
                Query(Y) :- R(Y).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto magicTargetClauses = tu->getProgram().getClauses(qn("@magic.Target.{b}"));

    EXPECT_EQ(1, magicTargetClauses.size());
    if (magicTargetClauses.empty()) return;
    EXPECT_EQ("@magic.Target.{b}(Y) :- \n   @magic.R.{f}(),\n   Source(X),\n   X = Y.",
            toString(*magicTargetClauses[0]));
}

TEST(Transformers, MagicSetOmitsUnconstrainingRightSideEquality) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl TargetSource(Y:number)
                .decl Target(Y:number)
                .decl Other(Z:number)
                .decl R(Y:number)
                .decl Query()

                Other(1).
                .input TargetSource
                Target(Y) :- TargetSource(Y).
                R(Y) :- Target(Y), Y = Z, Other(Z).
                Query() :- R(1).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto magicTargetClauses = tu->getProgram().getClauses(qn("@magic.Target.{b}"));

    EXPECT_EQ(1, magicTargetClauses.size());
    if (magicTargetClauses.empty()) return;
    EXPECT_EQ("@magic.Target.{b}(Y) :- \n   @magic.R.{b}(Y).", toString(*magicTargetClauses[0]));
}

TEST(Transformers, MagicSetProjectsGuaranteedEqualDemandFields) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl P(X:number, Y:number)
                .decl QSource(X:number, Y:number)
                .decl Q(X:number, Y:number)
                .decl Query(X:number, Y:number)

                P(1, 1).
                P(1, 2).
                .input QSource
                Q(X, Y) :- QSource(X, Y), X = Y.
                Query(X, Y) :- P(X, Y), Q(X, Y).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Q.{bf}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Q.{bb}")));
    const auto magicQClauses = program.getClauses(qn("@magic.Q.{bf}"));
    EXPECT_EQ(1, magicQClauses.size());
    if (magicQClauses.empty()) return;
    EXPECT_EQ("@magic.Q.{bf}(X) :- \n   P(X,Y).", toString(*magicQClauses[0]));
}

TEST(Transformers, MagicSetProjectsDemandFieldsByFanoutEstimate) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"
                .pragma "magic-fanout" "Q:0=1"

                .decl P(X:number, Y:number)
                .decl QSource(X:number, Y:number)
                .decl Q(X:number, Y:number)
                .decl Query(X:number, Y:number)

                P(1, 1).
                .input QSource
                Q(X, Y) :- QSource(X, Y).
                Query(X, Y) :- P(X, Y), Q(X, Y).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Q.{bf}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Q.{bb}")));
    const auto magicQClauses = program.getClauses(qn("@magic.Q.{bf}"));
    EXPECT_EQ(1, magicQClauses.size());
    if (magicQClauses.empty()) return;
    EXPECT_EQ("@magic.Q.{bf}(X) :- \n   P(X,Y).", toString(*magicQClauses[0]));
}

TEST(Transformers, MagicSetProjectsDemandFieldsByDistinctValueEstimate) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"
                .pragma "magic-cardinality" "Q=100"
                .pragma "magic-distinct" "Q:0=100"

                .decl P(X:number, Y:number)
                .decl QSource(X:number, Y:number)
                .decl Q(X:number, Y:number)
                .decl Query(X:number, Y:number)

                P(1, 1).
                .input QSource
                Q(X, Y) :- QSource(X, Y).
                Query(X, Y) :- P(X, Y), Q(X, Y).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Q.{bf}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Q.{bb}")));
    const auto magicQClauses = program.getClauses(qn("@magic.Q.{bf}"));
    EXPECT_EQ(1, magicQClauses.size());
    if (magicQClauses.empty()) return;
    EXPECT_EQ("@magic.Q.{bf}(X) :- \n   P(X,Y).", toString(*magicQClauses[0]));
}

TEST(Transformers, MagicSetRetainsDemandFieldsWithCardinalityOnlyEstimate) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"
                .pragma "magic-cardinality" "Q=100"

                .decl P(X:number, Y:number)
                .decl QSource(X:number, Y:number)
                .decl Q(X:number, Y:number)
                .decl Query(X:number, Y:number)

                P(1, 1).
                .input QSource
                Q(X, Y) :- QSource(X, Y).
                Query(X, Y) :- P(X, Y), Q(X, Y).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Q.{bb}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Q.{bf}")));
    const auto magicQClauses = program.getClauses(qn("@magic.Q.{bb}"));
    EXPECT_EQ(1, magicQClauses.size());
    if (magicQClauses.empty()) return;
    EXPECT_EQ("@magic.Q.{bb}(X,Y) :- \n   P(X,Y).", toString(*magicQClauses[0]));
}

TEST(Transformers, MagicSetProjectsDemandFieldsForSingletonTargetEstimate) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"
                .pragma "magic-cardinality" "Q=1"

                .decl P(X:number)
                .decl QSource(X:number)
                .decl Q(X:number)
                .decl Query(X:number)

                P(1).
                QSource(1).
                Q(X) :- QSource(X).
                Query(X) :- P(X), Q(X).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Q.{f}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Q.{b}")));
    const auto magicQClauses = program.getClauses(qn("@magic.Q.{f}"));
    EXPECT_EQ(1, magicQClauses.size());
    if (magicQClauses.empty()) return;
    EXPECT_EQ("@magic.Q.{f}().", toString(*magicQClauses[0]));
}

TEST(Transformers, MagicSetRetainsDemandFieldsWithoutGuaranteedEquality) {
    Global glb;
    glb.config().set("magic-transform", "*");
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .pragma "magic-cost-fallback" "off"

                .decl P(X:number, Y:number)
                .decl QSourceOne(X:number, Y:number)
                .decl QSourceTwo(X:number, Y:number)
                .decl Q(X:number, Y:number)
                .decl Query(X:number, Y:number)

                P(1, 1).
                .input QSourceOne
                .input QSourceTwo
                Q(X, Y) :- QSourceOne(X, Y), X = Y.
                Q(X, Y) :- QSourceTwo(X, Y).
                Query(X, Y) :- P(X, Y), Q(X, Y).
                .output Query
            )",
            errorReport, debugReport);

    mk<MagicSetTransformer>()->apply(*tu);
    const auto& program = tu->getProgram();

    EXPECT_NE(nullptr, program.getRelation(qn("Q.{bb}")));
    EXPECT_EQ(nullptr, program.getRelation(qn("Q.{bf}")));
}

/**
 * Test the magic-set transformation on an example that covers all subtransformers, namely:
 *      (1) NormaliseDatabaseTransformer
 *      (2) LabelDatabaseTransformer
 *      (3) AdornDatabaseTransformer
 *      (4) MagicSetTransformer
 */
TEST(Transformers, MagicSetComprehensive) {
    Global glb;
    ErrorReport e;
    DebugReport d(glb);

    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                // Stratum 0 - Base Relations
                .decl BaseOne(X:number) magic
                .decl BaseTwo(X:number) magic
                .input BaseOne, BaseTwo

                // Stratum 1 [depends on: 0]
                .decl A(X:number) magic
                .decl B(X:number) magic
                A(X) :- BaseOne(X).
                A(X) :- BaseOne(X), B(X).
                B(X) :- BaseTwo(X), A(X).

                // Stratum 2 [depends on: 0,1]
                .decl C(X:number) magic
                C(X) :- BaseTwo(X), A(X), B(X), X != 1.

                // Stratum 3 [depends on: 0,1]
                .decl R(X:number) magic
                R(X) :- BaseTwo(X), A(X), B(X), X != 0.

                // Stratum 4 [depends on: 0,1,2,3]
                .decl D(X:number) magic
                D(X) :- BaseOne(X), A(X), !C(X), !R(X).

                // Stratum 4 - Query [depends on: 0,1,4]
                .decl Query(X:number) magic
                .output Query
                Query(X) :- BaseOne(X), D(X), A(X).
            )",
            e, d);

    auto& program = tu->getProgram();

    // Test helpers
    auto mappifyRelations = [&](const Program& program) {
        std::map<std::string, std::multiset<std::string>> result;
        for (const auto* rel : program.getRelations()) {
            std::multiset<std::string> clauseStrings;
            auto relName = rel->getQualifiedName();
            for (auto&& clause : program.getClauses(*rel)) {
                clauseStrings.insert(toString(*clause));
            }
            result[toString(relName)] = clauseStrings;
        }
        return result;
    };
    auto checkRelMapEq = [&](const std::map<std::string, std::multiset<std::string>> left,
                                 const std::map<std::string, std::multiset<std::string>> right) {
        EXPECT_EQ(left.size(), right.size());
        for (const auto& [name, clauses] : left) {
            EXPECT_TRUE(contains(right, name));
            EXPECT_EQ(clauses, right.at(name));
        }
    };

    /* Stage 1: Database normalisation */
    // Constants should now be extracted from the inequality constraints
    mk<MagicSetTransformer::NormaliseDatabaseTransformer>()->apply(*tu);
    const auto relations1 = program.getRelations();
    EXPECT_EQ(8, program.getRelations().size());
    EXPECT_EQ(7, program.getClauses().size());

    auto expectedNormalisation = std::map<std::string, std::multiset<std::string>>({
            {"BaseOne", {}},
            {"BaseTwo", {}},
            {"A", {"A(X) :- \n   BaseOne(X).", "A(X) :- \n   BaseOne(X),\n   B(X)."}},
            {"B", {"B(X) :- \n   BaseTwo(X),\n   A(X)."}},
            {"C", {"C(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   @abdul0 = 1."}},
            {"R", {"R(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   @abdul0 = 0."}},
            {"D", {"D(X) :- \n   BaseOne(X),\n   A(X),\n   !C(X),\n   !R(X)."}},
            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D(X),\n   A(X)."}},
    });
    checkRelMapEq(expectedNormalisation, mappifyRelations(program));

    /* Stage 2: Database negative and positive labelling, keeping only the relevant ones */
    /* Stage 2.1: Negative labelling */
    mk<MagicSetTransformer::LabelDatabaseTransformer::NegativeLabellingTransformer>()->apply(*tu);
    EXPECT_EQ(14, program.getRelations().size());
    EXPECT_EQ(14, program.getClauses().size());

    auto expectedNegLabelling = std::map<std::string, std::multiset<std::string>>({
            // Original strata - neglabels should appear on all negated appearances of relations
            {"BaseOne", {}},
            {"BaseTwo", {}},
            {"A", {"A(X) :- \n   BaseOne(X).", "A(X) :- \n   BaseOne(X),\n   B(X)."}},
            {"B", {"B(X) :- \n   BaseTwo(X),\n   A(X)."}},
            {"C", {"C(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   @abdul0 = 1."}},
            {"R", {"R(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   @abdul0 = 0."}},
            {"D", {"D(X) :- \n   BaseOne(X),\n   A(X),\n   !@neglabel.C(X),\n   !@neglabel.R(X)."}},
            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D(X),\n   A(X)."}},

            // Neglaelled strata - relations should be copied and neglabelled one stratum at a time
            {"@neglabel.A", {"@neglabel.A(X) :- \n   BaseOne(X).",
                                    "@neglabel.A(X) :- \n   BaseOne(X),\n   @neglabel.B(X)."}},
            {"@neglabel.B", {"@neglabel.B(X) :- \n   BaseTwo(X),\n   @neglabel.A(X)."}},
            {"@neglabel.C", {"@neglabel.C(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   "
                             "@abdul0 = 1."}},
            {"@neglabel.R", {"@neglabel.R(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   "
                             "@abdul0 = 0."}},
            {"@neglabel.D", {"@neglabel.D(X) :- \n   BaseOne(X),\n   A(X),\n   !@neglabel.C(X),\n   "
                             "!@neglabel.R(X)."}},
            {"@neglabel.Query", {"@neglabel.Query(X) :- \n   BaseOne(X),\n   D(X),\n   A(X)."}},
    });
    checkRelMapEq(expectedNegLabelling, mappifyRelations(program));

    /* Stage 2.2: Positive labelling */
    mk<MagicSetTransformer::LabelDatabaseTransformer::PositiveLabellingTransformer>()->apply(*tu);
    EXPECT_EQ(33, program.getRelations().size());
    EXPECT_EQ(27, program.getClauses().size());

    auto expectedPosLabelling = std::map<std::string, std::multiset<std::string>>({
            // Original strata should remain the same
            {"BaseOne", {}},
            {"BaseTwo", {}},
            {"A", {"A(X) :- \n   BaseOne(X).", "A(X) :- \n   BaseOne(X),\n   B(X)."}},
            {"B", {"B(X) :- \n   BaseTwo(X),\n   A(X)."}},
            {"C", {"C(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   @abdul0 = 1."}},
            {"R", {"R(X) :- \n   BaseTwo(X),\n   A(X),\n   B(X),\n   X != @abdul0,\n   @abdul0 = 0."}},
            {"D", {"D(X) :- \n   BaseOne(X),\n   A(X),\n   !@neglabel.C(X),\n   !@neglabel.R(X)."}},
            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D(X),\n   A(X)."}},

            // Poslabelled + neglabelled strata - poslabel all positive derived literals
            {"@neglabel.A", {"@neglabel.A(X) :- \n   BaseOne(X).",
                                    "@neglabel.A(X) :- \n   BaseOne(X),\n   @neglabel.B(X)."}},
            {"@neglabel.B", {"@neglabel.B(X) :- \n   BaseTwo(X),\n   @neglabel.A(X)."}},
            {"@neglabel.C", {"@neglabel.C(X) :- \n   BaseTwo(X),\n   @poscopy_1.A(X),\n   @poscopy_1.B(X),\n "
                             "  X != @abdul0,\n   "
                             "@abdul0 = 1."}},
            {"@neglabel.R", {"@neglabel.R(X) :- \n   BaseTwo(X),\n   @poscopy_2.A(X),\n   @poscopy_2.B(X),\n "
                             "  X != @abdul0,\n   "
                             "@abdul0 = 0."}},
            {"@neglabel.D",
                    {"@neglabel.D(X) :- \n   BaseOne(X),\n   @poscopy_3.A(X),\n   !@neglabel.C(X),\n   "
                     "!@neglabel.R(X)."}},
            {"@neglabel.Query",
                    {"@neglabel.Query(X) :- \n   BaseOne(X),\n   @poscopy_1.D(X),\n   @poscopy_4.A(X)."}},

            // Copies of input stratum
            {"@poscopy_1.BaseOne", {}},
            {"@poscopy_1.BaseTwo", {}},
            {"@poscopy_2.BaseOne", {}},
            {"@poscopy_2.BaseTwo", {}},
            {"@poscopy_3.BaseOne", {}},
            {"@poscopy_3.BaseTwo", {}},
            {"@poscopy_4.BaseOne", {}},
            {"@poscopy_4.BaseTwo", {}},
            {"@poscopy_5.BaseOne", {}},
            {"@poscopy_5.BaseTwo", {}},

            // Copies of {A,B} stratum
            {"@poscopy_1.A", {"@poscopy_1.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_1.A(X) :- \n   BaseOne(X),\n   @poscopy_1.B(X)."}},
            {"@poscopy_1.B", {"@poscopy_1.B(X) :- \n   BaseTwo(X),\n   @poscopy_1.A(X)."}},
            {"@poscopy_2.A", {"@poscopy_2.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_2.A(X) :- \n   BaseOne(X),\n   @poscopy_2.B(X)."}},
            {"@poscopy_2.B", {"@poscopy_2.B(X) :- \n   BaseTwo(X),\n   @poscopy_2.A(X)."}},
            {"@poscopy_3.A", {"@poscopy_3.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_3.A(X) :- \n   BaseOne(X),\n   @poscopy_3.B(X)."}},
            {"@poscopy_3.B", {"@poscopy_3.B(X) :- \n   BaseTwo(X),\n   @poscopy_3.A(X)."}},
            {"@poscopy_4.A", {"@poscopy_4.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_4.A(X) :- \n   BaseOne(X),\n   @poscopy_4.B(X)."}},
            {"@poscopy_4.B", {"@poscopy_4.B(X) :- \n   BaseTwo(X),\n   @poscopy_4.A(X)."}},

            // Copies of {D} stratum
            {"@poscopy_1.D", {"@poscopy_1.D(X) :- \n   BaseOne(X),\n   @poscopy_4.A(X),\n   "
                              "!@neglabel.C(X),\n   !@neglabel.R(X)."}},
    });
    checkRelMapEq(expectedPosLabelling, mappifyRelations(program));

    /* Stage 2.3: Remove unnecessary labelled relations */
    mk<RemoveRedundantRelationsTransformer>()->apply(*tu);
    EXPECT_EQ(12, program.getRelations().size());
    EXPECT_EQ(13, program.getClauses().size());

    auto expectedFullLabelling = std::map<std::string, std::multiset<std::string>>({
            // Original strata
            {"BaseOne", {}},
            {"BaseTwo", {}},
            {"A", {"A(X) :- \n   BaseOne(X).", "A(X) :- \n   BaseOne(X),\n   B(X)."}},
            {"B", {"B(X) :- \n   BaseTwo(X),\n   A(X)."}},
            {"D", {"D(X) :- \n   BaseOne(X),\n   A(X),\n   !@neglabel.C(X),\n   !@neglabel.R(X)."}},
            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D(X),\n   A(X)."}},

            // Neglabelled strata
            {"@neglabel.C", {"@neglabel.C(X) :- \n   BaseTwo(X),\n   @poscopy_1.A(X),\n   @poscopy_1.B(X),\n "
                             "  X != @abdul0,\n   "
                             "@abdul0 = 1."}},
            {"@neglabel.R", {"@neglabel.R(X) :- \n   BaseTwo(X),\n   @poscopy_2.A(X),\n   @poscopy_2.B(X),\n "
                             "  X != @abdul0,\n   "
                             "@abdul0 = 0."}},

            // Poslabelled strata
            {"@poscopy_1.A", {"@poscopy_1.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_1.A(X) :- \n   BaseOne(X),\n   @poscopy_1.B(X)."}},
            {"@poscopy_1.B", {"@poscopy_1.B(X) :- \n   BaseTwo(X),\n   @poscopy_1.A(X)."}},
            {"@poscopy_2.A", {"@poscopy_2.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_2.A(X) :- \n   BaseOne(X),\n   @poscopy_2.B(X)."}},
            {"@poscopy_2.B", {"@poscopy_2.B(X) :- \n   BaseTwo(X),\n   @poscopy_2.A(X)."}},
    });
    checkRelMapEq(expectedFullLabelling, mappifyRelations(program));

    /* Stage 3: Database adornment */
    /* Stage 3.1: Adornment algorithm */
    mk<MagicSetTransformer::AdornDatabaseTransformer>()->apply(*tu);
    EXPECT_EQ(19, program.getRelations().size());
    EXPECT_EQ(23, program.getClauses().size());

    auto expectedAdornment = std::map<std::string, std::multiset<std::string>>({
            {"BaseOne", {}},
            {"BaseTwo", {}},
            {"A", {"A(X) :- \n   BaseOne(X).", "A(X) :- \n   BaseOne(X),\n   B(X)."}},
            {"B", {"B(X) :- \n   BaseTwo(X),\n   A(X)."}},
            {"D", {"D(X) :- \n   BaseOne(X),\n   A(X),\n   !@neglabel.C(X),\n   !@neglabel.R(X)."}},

            {"@neglabel.C", {"@neglabel.C(X) :- \n   BaseTwo(X),\n   @poscopy_1.A.{b}(X),\n   "
                             "@poscopy_1.B.{b}(X),\n   X != @abdul0,\n   @abdul0 = 1."}},
            {"@neglabel.R", {"@neglabel.R(X) :- \n   BaseTwo(X),\n   @poscopy_2.A.{b}(X),\n   "
                             "@poscopy_2.B.{b}(X),\n   X != @abdul0,\n   @abdul0 = 0."}},
            {"@poscopy_1.A", {"@poscopy_1.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_1.A(X) :- \n   BaseOne(X),\n   @poscopy_1.B(X)."}},
            {"@poscopy_1.B", {"@poscopy_1.B(X) :- \n   BaseTwo(X),\n   @poscopy_1.A(X)."}},
            {"@poscopy_2.A", {"@poscopy_2.A(X) :- \n   BaseOne(X).",
                                     "@poscopy_2.A(X) :- \n   BaseOne(X),\n   @poscopy_2.B(X)."}},
            {"@poscopy_2.B", {"@poscopy_2.B(X) :- \n   BaseTwo(X),\n   @poscopy_2.A(X)."}},

            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D.{b}(X),\n   A.{b}(X)."}},
            {"A.{b}", {"A.{b}(X) :- \n   BaseOne(X).", "A.{b}(X) :- \n   BaseOne(X),\n   B.{b}(X)."}},
            {"B.{b}", {"B.{b}(X) :- \n   BaseTwo(X),\n   A.{b}(X)."}},
            {"D.{b}",
                    {"D.{b}(X) :- \n   BaseOne(X),\n   A.{b}(X),\n   !@neglabel.C(X),\n   !@neglabel.R(X)."}},
            {"@poscopy_1.A.{b}", {"@poscopy_1.A.{b}(X) :- \n   BaseOne(X).",
                                         "@poscopy_1.A.{b}(X) :- \n   BaseOne(X),\n   @poscopy_1.B.{b}(X)."}},
            {"@poscopy_1.B.{b}", {"@poscopy_1.B.{b}(X) :- \n   BaseTwo(X),\n   @poscopy_1.A.{b}(X)."}},
            {"@poscopy_2.A.{b}", {"@poscopy_2.A.{b}(X) :- \n   BaseOne(X).",
                                         "@poscopy_2.A.{b}(X) :- \n   BaseOne(X),\n   @poscopy_2.B.{b}(X)."}},
            {"@poscopy_2.B.{b}", {"@poscopy_2.B.{b}(X) :- \n   BaseTwo(X),\n   @poscopy_2.A.{b}(X)."}},

    });
    checkRelMapEq(expectedAdornment, mappifyRelations(program));

    /* Stage 2.3: Remove no longer necessary relations */
    mk<RemoveRedundantRelationsTransformer>()->apply(*tu);
    EXPECT_EQ(12, program.getRelations().size());
    EXPECT_EQ(13, program.getClauses().size());

    auto expectedFinalAdornment = std::map<std::string, std::multiset<std::string>>({
            {"BaseOne", {}},
            {"BaseTwo", {}},
            {"@neglabel.C", {"@neglabel.C(X) :- \n   BaseTwo(X),\n   @poscopy_1.A.{b}(X),\n   "
                             "@poscopy_1.B.{b}(X),\n   X != @abdul0,\n   @abdul0 = 1."}},
            {"@neglabel.R", {"@neglabel.R(X) :- \n   BaseTwo(X),\n   @poscopy_2.A.{b}(X),\n   "
                             "@poscopy_2.B.{b}(X),\n   X != @abdul0,\n   @abdul0 = 0."}},
            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D.{b}(X),\n   A.{b}(X)."}},
            {"A.{b}", {"A.{b}(X) :- \n   BaseOne(X).", "A.{b}(X) :- \n   BaseOne(X),\n   B.{b}(X)."}},
            {"B.{b}", {"B.{b}(X) :- \n   BaseTwo(X),\n   A.{b}(X)."}},
            {"D.{b}",
                    {"D.{b}(X) :- \n   BaseOne(X),\n   A.{b}(X),\n   !@neglabel.C(X),\n   !@neglabel.R(X)."}},
            {"@poscopy_1.A.{b}", {"@poscopy_1.A.{b}(X) :- \n   BaseOne(X).",
                                         "@poscopy_1.A.{b}(X) :- \n   BaseOne(X),\n   @poscopy_1.B.{b}(X)."}},
            {"@poscopy_1.B.{b}", {"@poscopy_1.B.{b}(X) :- \n   BaseTwo(X),\n   @poscopy_1.A.{b}(X)."}},
            {"@poscopy_2.A.{b}", {"@poscopy_2.A.{b}(X) :- \n   BaseOne(X).",
                                         "@poscopy_2.A.{b}(X) :- \n   BaseOne(X),\n   @poscopy_2.B.{b}(X)."}},
            {"@poscopy_2.B.{b}", {"@poscopy_2.B.{b}(X) :- \n   BaseTwo(X),\n   @poscopy_2.A.{b}(X)."}},

    });
    checkRelMapEq(expectedFinalAdornment, mappifyRelations(program));

    /* Stage 4: MST core transformation */
    mk<MagicSetTransformer::MagicSetCoreTransformer>()->apply(*tu);
    EXPECT_EQ(19, program.getRelations().size());
    EXPECT_EQ(26, program.getClauses().size());

    auto finalProgram = std::map<std::string, std::multiset<std::string>>({
            {"BaseOne", {}},
            {"BaseTwo", {}},

            {"@neglabel.C", {"@neglabel.C(X) :- \n   BaseTwo(X),\n   @poscopy_1.A.{b}(X),\n   "
                             "@poscopy_1.B.{b}(X),\n   X != @abdul0,\n   @abdul0 = 1."}},
            {"@neglabel.R", {"@neglabel.R(X) :- \n   BaseTwo(X),\n   @poscopy_2.A.{b}(X),\n   "
                             "@poscopy_2.B.{b}(X),\n   X != @abdul0,\n   @abdul0 = 0."}},

            {"A.{b}", {"A.{b}(X) :- \n   @magic.A.{b}(X),\n   BaseOne(X),\n   B.{b}(X).",
                              "A.{b}(X) :- \n   @magic.A.{b}(X),\n   BaseOne(X)."}},
            {"B.{b}", {"B.{b}(X) :- \n   @magic.B.{b}(X),\n   BaseTwo(X),\n   A.{b}(X)."}},
            {"D.{b}", {"D.{b}(X) :- \n   @magic.D.{b}(X),\n   BaseOne(X),\n   A.{b}(X),\n   "
                       "!@neglabel.C(X),\n   !@neglabel.R(X)."}},

            {"@poscopy_1.A.{b}", {"@poscopy_1.A.{b}(X) :- \n   @magic.@poscopy_1.A.{b}(X),\n   BaseOne(X).",
                                         "@poscopy_1.A.{b}(X) :- \n   @magic.@poscopy_1.A.{b}(X),\n   "
                                         "BaseOne(X),\n   @poscopy_1.B.{b}(X)."}},
            {"@poscopy_1.B.{b}", {"@poscopy_1.B.{b}(X) :- \n   @magic.@poscopy_1.B.{b}(X),\n   BaseTwo(X),\n "
                                  "  @poscopy_1.A.{b}(X)."}},
            {"@poscopy_2.A.{b}", {"@poscopy_2.A.{b}(X) :- \n   @magic.@poscopy_2.A.{b}(X),\n   BaseOne(X).",
                                         "@poscopy_2.A.{b}(X) :- \n   @magic.@poscopy_2.A.{b}(X),\n   "
                                         "BaseOne(X),\n   @poscopy_2.B.{b}(X)."}},
            {"@poscopy_2.B.{b}", {"@poscopy_2.B.{b}(X) :- \n   @magic.@poscopy_2.B.{b}(X),\n   BaseTwo(X),\n "
                                  "  @poscopy_2.A.{b}(X)."}},

            {"Query", {"Query(X) :- \n   BaseOne(X),\n   D.{b}(X),\n   A.{b}(X)."}},

            // Magic rules
            {"@magic.A.{b}", {"@magic.A.{b}(X) :- \n   @magic.B.{b}(X).", "@magic.A.{b}(X) :- \n   D.{b}(X).",
                                     "@magic.A.{b}(X) :- \n   @magic.D.{b}(X)."}},
            {"@magic.B.{b}", {"@magic.B.{b}(X) :- \n   @magic.A.{b}(X)."}},
            {"@magic.D.{b}", {"@magic.D.{b}(X) :- \n   BaseOne(X)."}},
            {"@magic.@poscopy_1.A.{b}", {"@magic.@poscopy_1.A.{b}(X) :- \n   BaseTwo(X),\n   @abdul0 = 1.",
                                                "@magic.@poscopy_1.A.{b}(X) :- \n   "
                                                "@magic.@poscopy_1.B.{b}(X)."}},
            {"@magic.@poscopy_2.A.{b}", {"@magic.@poscopy_2.A.{b}(X) :- \n   BaseTwo(X),\n   @abdul0 = 0.",
                                                "@magic.@poscopy_2.A.{b}(X) :- \n   "
                                                "@magic.@poscopy_2.B.{b}(X)."}},
            {"@magic.@poscopy_1.B.{b}",
                    {"@magic.@poscopy_1.B.{b}(X) :- \n   @poscopy_1.A.{b}(X),\n   @abdul0 = "
                     "1.",
                            "@magic.@poscopy_1.B.{b}(X) :- \n   @magic.@poscopy_1.A.{b}(X)."}},
            {"@magic.@poscopy_2.B.{b}",
                    {"@magic.@poscopy_2.B.{b}(X) :- \n   @poscopy_2.A.{b}(X),\n   @abdul0 = "
                     "0.",
                            "@magic.@poscopy_2.B.{b}(X) :- \n   @magic.@poscopy_2.A.{b}(X)."}},
    });
    checkRelMapEq(finalProgram, mappifyRelations(program));
}
}  // namespace souffle::ast::transform::test
