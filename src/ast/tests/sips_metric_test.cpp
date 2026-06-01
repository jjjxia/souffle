/*
 * Souffle - A Datalog Compiler
 * Copyright (c) 2026 The Souffle Developers. All rights reserved
 * Licensed under the Universal Permissive License v 1.0 as shown at:
 * - https://opensource.org/licenses/UPL.txt
 * - <souffle root>/licenses/SOUFFLE-UPL.txt
 */

/************************************************************************
 *
 * @file sips_metric_test.cpp
 *
 * Tests souffle's SIPS cost metrics.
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
#include <string>
#include <vector>

namespace souffle::ast {

namespace test {

TEST(SipsMetric, MaxRatioUsesFractionalCosts) {
    Global glb;
    ErrorReport e;
    DebugReport d(glb);

    Own<TranslationUnit> tu = ParserDriver::parseTranslationUnit(glb,
            R"(
                .decl seed(x:number, y:number)
                .decl low(x:number, z:number)
                .decl high(x:number, y:number, w:number)
                .decl result(z:number, w:number)

                result(z, w) :- seed(x, y), low(x, z), high(x, y, w).
            )",
            e, d);

    auto* clause = tu->getProgram().getClauses(QualifiedName::fromString("result"))[0];
    MaxRatioSips sips(*tu);

    EXPECT_EQ(std::vector<std::size_t>({0, 2, 1}), sips.getReordering(clause, {"seed", "low", "high"}));
}

}  // namespace test
}  // namespace souffle::ast
