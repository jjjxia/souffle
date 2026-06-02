/*
 * Souffle - A Datalog Compiler
 * Copyright (c) 2026, The Souffle Developers. All rights reserved.
 * Licensed under the Universal Permissive License v 1.0 as shown at:
 * - https://opensource.org/licenses/UPL
 * - <souffle root>/licenses/SOUFFLE-UPL.txt
 */

/************************************************************************
 *
 * @file sips_metric_test.cpp
 *
 * Tests souffle's RAM SIPS metrics.
 *
 ***********************************************************************/

#include "tests/test.h"

#include "Global.h"
#include "ast/Program.h"
#include "ast/QualifiedName.h"
#include "ast/TranslationUnit.h"
#include "ast2ram/utility/SipsMetric.h"
#include "parser/ParserDriver.h"
#include "reports/DebugReport.h"
#include "reports/ErrorReport.h"
#include <string_view>
#include <vector>

namespace souffle::ast::test {

QualifiedName qn(std::string_view s) {
    return QualifiedName::fromString(s);
}

TEST(SipsMetric, MaxRatioUsesFractionalBoundRatio) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Seed(X:number)
                .decl Lower(X:number, Y:number)
                .decl Higher(X:number, Y:number, Z:number)
                .decl Result(X:number, Y:number, Z:number)

                Result(X, Y, Z) :- Seed(X), Lower(X, Y), Higher(X, X, Z).
            )",
            errorReport, debugReport);

    const auto* clause = tu->getProgram().getClauses(qn("Result"))[0];
    const MaxRatioSips metric(*tu);
    const auto order = metric.getReordering(clause, {"Seed", "Lower", "Higher"});

    ASSERT_TRUE(order.size() == 3);
    EXPECT_EQ(0, order[0]);
    EXPECT_EQ(2, order[1]);
    EXPECT_EQ(1, order[2]);
}

TEST(SipsMetric, LeastFreeVarsCountsUnboundVariables) {
    Global glb;
    ErrorReport errorReport;
    DebugReport debugReport(glb);
    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl Seed(X:number)
                .decl Low(Z:number, W:number)
                .decl High(X:number, Y:number)
                .decl Result(Y:number, Z:number, W:number)

                Result(Y, Z, W) :- Seed(X), Low(Z, W), High(X, Y).
            )",
            errorReport, debugReport);

    const auto* clause = tu->getProgram().getClauses(qn("Result"))[0];
    const LeastFreeVarsSips metric(*tu);
    const auto order = metric.getReordering(clause, {"Seed", "Low", "High"});

    ASSERT_TRUE(order.size() == 3);
    EXPECT_EQ(0, order[0]);
    EXPECT_EQ(2, order[1]);
    EXPECT_EQ(1, order[2]);
}

}  // namespace souffle::ast::test
