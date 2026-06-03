/*
 * Souffle - A Datalog Compiler
 * Copyright (c) 2017, The Souffle Developers. All rights reserved.
 * Licensed under the Universal Permissive License v 1.0 as shown at:
 * - https://opensource.org/licenses/UPL
 * - <souffle root>/licenses/SOUFFLE-UPL.txt
 */

/************************************************************************
 *
 * @file MagicSet.cpp
 *
 * Define classes and functionality related to the magic set transformation.
 *
 ***********************************************************************/

#include "ast/transform/MagicSet.h"
#include "Global.h"
#include "ast/Aggregator.h"
#include "ast/BinaryConstraint.h"
#include "ast/Constant.h"
#include "ast/Directive.h"
#include "ast/Node.h"
#include "ast/Pragma.h"
#include "ast/Program.h"
#include "ast/QualifiedName.h"
#include "ast/RecordInit.h"
#include "ast/Relation.h"
#include "ast/SubsumptiveClause.h"
#include "ast/TranslationUnit.h"
#include "ast/UnnamedVariable.h"
#include "ast/UserDefinedAggregator.h"
#include "ast/Variable.h"
#include "ast/analysis/IOType.h"
#include "ast/analysis/PrecedenceGraph.h"
#include "ast/analysis/ProfileUse.h"
#include "ast/analysis/SCCGraph.h"
#include "ast/analysis/typesystem/PolymorphicObjects.h"
#include "ast/utility/BindingStore.h"
#include "ast/utility/Utils.h"
#include "ast/utility/Visitor.h"
#include "souffle/BinaryConstraintOps.h"
#include "souffle/utility/ContainerUtil.h"
#include "souffle/utility/FileUtil.h"
#include "souffle/utility/FunctionalUtil.h"
#include "souffle/utility/MiscUtil.h"
#include "souffle/utility/StringUtil.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace souffle::ast::transform {
using NormaliseDatabaseTransformer = MagicSetTransformer::NormaliseDatabaseTransformer;
using LabelDatabaseTransformer = MagicSetTransformer::LabelDatabaseTransformer;
using AdornDatabaseTransformer = MagicSetTransformer::AdornDatabaseTransformer;
using MagicSetCoreTransformer = MagicSetTransformer::MagicSetCoreTransformer;

using NegativeLabellingTransformer =
        MagicSetTransformer::LabelDatabaseTransformer::NegativeLabellingTransformer;
using PositiveLabellingTransformer =
        MagicSetTransformer::LabelDatabaseTransformer::PositiveLabellingTransformer;

MagicSetCostGraph::Edge MagicSetCostGraph::edge(std::string from, std::string to) {
    return {std::move(from), std::move(to)};
}

void MagicSetCostGraph::setColumnSize(std::string field, double size) {
    if (!std::isfinite(size) || size < 0) return;
    columnSizes[std::move(field)] = size;
}

std::optional<double> MagicSetCostGraph::getColumnSize(const std::string& field) const {
    const auto it = columnSizes.find(field);
    if (it == columnSizes.end()) return std::nullopt;
    return it->second;
}

void MagicSetCostGraph::setCardinalityCap(double cardinality) {
    if (!std::isfinite(cardinality) || cardinality < 0) return;
    cardinalityCap = std::min(cardinalityCap.value_or(cardinality), cardinality);
}

void MagicSetCostGraph::addRawDependency(Edge edge, double fanout) {
    if (!std::isfinite(fanout) || fanout < 0) return;
    const auto it = dependencies.find(edge);
    if (it == dependencies.end()) {
        dependencies[std::move(edge)] = fanout;
    } else {
        it->second = std::min(it->second, fanout);
    }
}

void MagicSetCostGraph::addDependency(std::string from, std::string to, double fanout) {
    addRawDependency(edge(std::move(from), std::move(to)), fanout);
}

std::optional<double> MagicSetCostGraph::getDependency(const std::string& from, const std::string& to) const {
    const auto it = dependencies.find(edge(from, to));
    if (it == dependencies.end()) return std::nullopt;
    return it->second;
}

void MagicSetCostGraph::selectFieldEquality(const std::string& lhs, const std::string& rhs) {
    equalities.insert(edge(lhs, rhs));
    equalities.insert(edge(rhs, lhs));
    addDependency(lhs, rhs, 1);
    addDependency(rhs, lhs, 1);

    const auto lhsSize = getColumnSize(lhs);
    const auto rhsSize = getColumnSize(rhs);
    if (lhsSize.has_value() && rhsSize.has_value()) {
        const auto equalitySize = std::min(*lhsSize, *rhsSize);
        columnSizes[lhs] = equalitySize;
        columnSizes[rhs] = equalitySize;
    }
}

void MagicSetCostGraph::selectConstantEquality(const std::string& field) {
    columnSizes[field] = 1;
}

bool MagicSetCostGraph::hasField(const std::string& field) const {
    return columnSizes.find(field) != columnSizes.end();
}

std::set<std::string> MagicSetCostGraph::getFields() const {
    std::set<std::string> fields;
    for (const auto& [field, _] : columnSizes)
        fields.insert(field);
    return fields;
}

std::optional<double> MagicSetCostGraph::estimateSize() const {
    if (columnSizes.empty()) return 1;

    std::optional<double> best;
    for (const auto& [root, rootSize] : columnSizes) {
        std::set<std::string> visited;
        std::vector<std::pair<std::string, double>> worklist{{root, rootSize}};
        visited.insert(root);
        double estimate = rootSize;

        while (!worklist.empty()) {
            const auto [field, fieldEstimate] = worklist.back();
            worklist.pop_back();
            for (const auto& [dependency, fanout] : dependencies) {
                if (dependency.first != field || visited.count(dependency.second) != 0) continue;
                const auto nextEstimate = fieldEstimate * fanout;
                estimate *= fanout;
                visited.insert(dependency.second);
                worklist.push_back({dependency.second, nextEstimate});
            }
        }

        bool complete = true;
        for (const auto& [field, size] : columnSizes) {
            if (visited.count(field) != 0) continue;
            complete = false;
            estimate *= size;
        }
        if (complete || !best.has_value()) {
            best = std::min(best.value_or(estimate), estimate);
        }
    }
    if (best.has_value() && cardinalityCap.has_value()) {
        best = std::min(*best, *cardinalityCap);
    } else if (cardinalityCap.has_value()) {
        best = cardinalityCap;
    }
    return best;
}

bool MagicSetCostGraph::approximatelyEquals(const MagicSetCostGraph& other) const {
    auto equal = [](double lhs, double rhs) { return std::abs(lhs - rhs) < 1.0e-9; };
    if (columnSizes.size() != other.columnSizes.size() || dependencies.size() != other.dependencies.size() ||
            equalities != other.equalities ||
            cardinalityCap.has_value() != other.cardinalityCap.has_value()) {
        return false;
    }
    if (cardinalityCap.has_value() && !equal(*cardinalityCap, *other.cardinalityCap)) return false;
    for (const auto& [field, size] : columnSizes) {
        const auto otherSize = other.columnSizes.find(field);
        if (otherSize == other.columnSizes.end() || !equal(size, otherSize->second)) return false;
    }
    for (const auto& [dependency, fanout] : dependencies) {
        const auto otherFanout = other.dependencies.find(dependency);
        if (otherFanout == other.dependencies.end() || !equal(fanout, otherFanout->second)) return false;
    }
    return true;
}

MagicSetCostGraph MagicSetCostGraph::intersection(
        const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs) {
    MagicSetCostGraph result;

    auto fields = lhs.getFields();
    const auto rhsFields = rhs.getFields();
    fields.insert(rhsFields.begin(), rhsFields.end());
    for (const auto& field : fields) {
        const auto lhsSize = lhs.getColumnSize(field);
        const auto rhsSize = rhs.getColumnSize(field);
        if (lhsSize.has_value() && rhsSize.has_value()) {
            result.setColumnSize(field, std::min(*lhsSize, *rhsSize));
        } else if (lhsSize.has_value()) {
            result.setColumnSize(field, *lhsSize);
        } else if (rhsSize.has_value()) {
            result.setColumnSize(field, *rhsSize);
        }
    }

    for (const auto& [dependency, fanout] : lhs.dependencies)
        result.addRawDependency(dependency, fanout);
    for (const auto& [dependency, fanout] : rhs.dependencies)
        result.addRawDependency(dependency, fanout);
    result.equalities = lhs.equalities;
    result.equalities.insert(rhs.equalities.begin(), rhs.equalities.end());
    if (lhs.cardinalityCap.has_value()) result.setCardinalityCap(*lhs.cardinalityCap);
    if (rhs.cardinalityCap.has_value()) result.setCardinalityCap(*rhs.cardinalityCap);
    return result;
}

MagicSetCostGraph MagicSetCostGraph::setUnion(const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs) {
    MagicSetCostGraph result;

    auto fields = lhs.getFields();
    const auto rhsFields = rhs.getFields();
    fields.insert(rhsFields.begin(), rhsFields.end());
    for (const auto& field : fields) {
        result.setColumnSize(
                field, lhs.getColumnSize(field).value_or(0) + rhs.getColumnSize(field).value_or(0));
    }

    std::set<Edge> edges;
    for (const auto& [dependency, _] : lhs.dependencies)
        edges.insert(dependency);
    for (const auto& [dependency, _] : rhs.dependencies)
        edges.insert(dependency);
    for (const auto& dependency : edges) {
        const auto lhsFanout = lhs.getDependency(dependency.first, dependency.second);
        const auto rhsFanout = rhs.getDependency(dependency.first, dependency.second);
        if (!lhsFanout.has_value() || !rhsFanout.has_value()) continue;

        const auto lhsDomain = lhs.getColumnSize(dependency.first).value_or(0);
        const auto rhsDomain = rhs.getColumnSize(dependency.first).value_or(0);
        const auto totalDomain = lhsDomain + rhsDomain;
        if (totalDomain == 0) continue;
        result.addDependency(dependency.first, dependency.second,
                (lhsDomain / totalDomain) * *lhsFanout + (rhsDomain / totalDomain) * *rhsFanout);
    }

    for (const auto& equality : lhs.equalities) {
        if (rhs.equalities.count(equality) != 0) result.equalities.insert(equality);
    }
    if (lhs.cardinalityCap.has_value() || rhs.cardinalityCap.has_value()) {
        result.setCardinalityCap(lhs.cardinalityCap.value_or(0) + rhs.cardinalityCap.value_or(0));
    }
    return result;
}

MagicSetCostGraph MagicSetCostGraph::cartesianProduct(
        const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs) {
    MagicSetCostGraph result;
    for (const auto& [field, size] : lhs.columnSizes)
        result.setColumnSize(field, size);
    for (const auto& [dependency, fanout] : lhs.dependencies)
        result.addRawDependency(dependency, fanout);
    result.equalities.insert(lhs.equalities.begin(), lhs.equalities.end());

    for (const auto& [field, size] : rhs.columnSizes)
        result.setColumnSize(field, size);
    for (const auto& [dependency, fanout] : rhs.dependencies)
        result.addRawDependency(dependency, fanout);
    result.equalities.insert(rhs.equalities.begin(), rhs.equalities.end());
    if (lhs.cardinalityCap.has_value() && rhs.cardinalityCap.has_value()) {
        result.setCardinalityCap(*lhs.cardinalityCap * *rhs.cardinalityCap);
    }
    return result;
}

MagicSetCostGraph MagicSetCostGraph::conjunction(const MagicSetCostGraph& lhs, const MagicSetCostGraph& rhs) {
    auto result = cartesianProduct(lhs, rhs);
    auto fields = lhs.getFields();
    const auto rhsFields = rhs.getFields();
    fields.insert(rhsFields.begin(), rhsFields.end());
    for (const auto& field : fields) {
        const auto lhsSize = lhs.getColumnSize(field);
        const auto rhsSize = rhs.getColumnSize(field);
        if (lhsSize.has_value() && rhsSize.has_value()) {
            result.setColumnSize(field, std::min(*lhsSize, *rhsSize));
        }
    }
    return result;
}

MagicSetCostGraph MagicSetCostGraph::widen(
        const MagicSetCostGraph& previous, const MagicSetCostGraph& next, double limit) {
    MagicSetCostGraph result;
    const auto wideningLimit = std::isfinite(limit) && limit >= 0 ? limit : 1.0e18;

    auto fields = previous.getFields();
    const auto nextFields = next.getFields();
    fields.insert(nextFields.begin(), nextFields.end());
    for (const auto& field : fields) {
        const auto previousSize = previous.getColumnSize(field);
        const auto nextSize = next.getColumnSize(field);
        if (!nextSize.has_value()) {
            if (previousSize.has_value()) result.setColumnSize(field, *previousSize);
        } else if (!previousSize.has_value() || *nextSize <= *previousSize) {
            result.setColumnSize(field, *nextSize);
        } else {
            result.setColumnSize(field, wideningLimit);
        }
    }

    std::set<Edge> edges;
    for (const auto& [dependency, _] : previous.dependencies)
        edges.insert(dependency);
    for (const auto& [dependency, _] : next.dependencies)
        edges.insert(dependency);
    for (const auto& dependency : edges) {
        const auto previousFanout = previous.getDependency(dependency.first, dependency.second);
        const auto nextFanout = next.getDependency(dependency.first, dependency.second);
        if (!nextFanout.has_value()) {
            if (previousFanout.has_value()) result.addRawDependency(dependency, *previousFanout);
        } else if (!previousFanout.has_value() || *nextFanout <= *previousFanout) {
            result.addRawDependency(dependency, *nextFanout);
        } else {
            result.addRawDependency(dependency, wideningLimit);
        }
    }

    result.equalities = next.equalities;
    if (previous.cardinalityCap.has_value() && next.cardinalityCap.has_value() &&
            *next.cardinalityCap > *previous.cardinalityCap) {
        result.setCardinalityCap(wideningLimit);
    } else if (next.cardinalityCap.has_value()) {
        result.setCardinalityCap(*next.cardinalityCap);
    } else if (previous.cardinalityCap.has_value()) {
        result.setCardinalityCap(*previous.cardinalityCap);
    }
    return result;
}

MagicSetCostGraph MagicSetCostGraph::renameFields(const std::map<std::string, std::string>& fieldMap) const {
    MagicSetCostGraph result;
    auto rename = [&](const std::string& field) {
        const auto it = fieldMap.find(field);
        return it == fieldMap.end() ? field : it->second;
    };

    for (const auto& [field, size] : columnSizes) {
        const auto renamedField = rename(field);
        const auto existing = result.columnSizes.find(renamedField);
        if (existing == result.columnSizes.end()) {
            result.setColumnSize(renamedField, size);
        } else {
            existing->second = std::min(existing->second, size);
        }
    }

    for (const auto& [dependency, fanout] : dependencies) {
        const auto from = rename(dependency.first);
        const auto to = rename(dependency.second);
        if (from == to) continue;
        result.addDependency(from, to, fanout);
    }

    for (const auto& equality : equalities) {
        const auto lhs = rename(equality.first);
        const auto rhs = rename(equality.second);
        if (lhs == rhs) continue;
        result.selectFieldEquality(lhs, rhs);
    }
    if (cardinalityCap.has_value()) result.setCardinalityCap(*cardinalityCap);
    return result;
}

MagicSetCostGraph MagicSetCostGraph::project(const std::set<std::string>& fields) const {
    MagicSetCostGraph result;
    for (const auto& field : fields) {
        const auto size = getColumnSize(field);
        if (size.has_value()) result.setColumnSize(field, *size);
    }

    std::map<Edge, double> best = dependencies;
    for (const auto& [field, _] : columnSizes) {
        best[edge(field, field)] = 1;
    }
    for (const auto& [via, _] : columnSizes) {
        for (const auto& [from, _fromSize] : columnSizes) {
            const auto first = best.find(edge(from, via));
            if (first == best.end()) continue;
            for (const auto& [to, _toSize] : columnSizes) {
                const auto second = best.find(edge(via, to));
                if (second == best.end()) continue;
                const auto candidate = first->second * second->second;
                const auto direct = best.find(edge(from, to));
                if (direct == best.end() || candidate < direct->second) {
                    best[edge(from, to)] = candidate;
                }
            }
        }
    }

    for (const auto& [dependency, fanout] : best) {
        if (dependency.first == dependency.second) continue;
        if (fields.count(dependency.first) == 0 || fields.count(dependency.second) == 0) continue;
        result.addRawDependency(dependency, fanout);
    }
    for (const auto& equality : equalities) {
        if (fields.count(equality.first) != 0 && fields.count(equality.second) != 0) {
            result.equalities.insert(equality);
        }
    }
    if (cardinalityCap.has_value()) result.setCardinalityCap(*cardinalityCap);
    return result;
}

namespace {
std::string getParameterOr(const Directive& directive, const std::string& key, std::string fallback) {
    return directive.hasParameter(key) ? directive.getParameter(key) : std::move(fallback);
}

std::string getRelationIOName(const Directive& directive, const Relation& relation) {
    return getParameterOr(directive, "name", relation.getQualifiedName().toString());
}

std::string getFactFileName(const Directive& directive, const Relation& relation) {
    auto name = getParameterOr(directive, "filename", getRelationIOName(directive, relation) + ".facts");
    if (!isAbsolute(name)) {
        name = getParameterOr(directive, "fact-dir", ".") + pathSeparator + name;
    }
    return name;
}

std::vector<std::string> splitFactLine(const std::string& line, const std::string& delimiter) {
    std::vector<std::string> result;
    for (auto column : splitView(line, delimiter)) {
        result.emplace_back(column);
    }
    return result;
}

std::optional<std::vector<std::vector<std::string>>> getInputFactRows(
        const Program& program, const Relation& relation) {
    const auto* relationInfo = program.getRelationInfo(relation.getQualifiedName());
    if (relationInfo == nullptr || relationInfo->directives.empty()) return std::nullopt;

    std::vector<std::vector<std::string>> rows;
    bool foundFileInput = false;
    for (const auto& directive : relationInfo->directives) {
        if (directive->getType() != DirectiveType::input) continue;
        const auto ioType = getParameterOr(*directive, "IO", "file");
        if (ioType != "file") continue;

        foundFileInput = true;
        std::ifstream input(getFactFileName(*directive, relation), std::ios::in | std::ios::binary);
        if (!input.is_open()) return std::nullopt;

        const bool hasHeader = getParameterOr(*directive, "headers", "false") == "true";
        const bool rfc4180 = getParameterOr(*directive, "rfc4180", "false") == "true";
        const auto delimiter = getParameterOr(*directive, "delimiter", rfc4180 ? "," : "\t");

        std::string line;
        if (hasHeader) {
            std::getline(input, line);
        }
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() && relation.getArity() != 0) continue;

            auto row = splitFactLine(line, delimiter);
            if (relation.getArity() != row.size()) return std::nullopt;
            rows.push_back(std::move(row));
        }
    }

    if (!foundFileInput) return std::nullopt;
    return rows;
}

std::optional<std::size_t> getInputFactCardinality(const Program& program, const Relation& relation) {
    const auto rows = getInputFactRows(program, relation);
    if (!rows.has_value()) return std::nullopt;
    return rows->size();
}
}  // namespace

MagicSetSipsCostModel::MagicSetSipsCostModel(
        const Program& program, std::map<std::string, double> relationCardinalities)
        : program(program), externalCardinalities(std::move(relationCardinalities)) {
    for (const auto& pragma : program.getPragmaDirectives()) {
        const auto& [key, value] = pragma->getkvp();
        if (key == "magic-cardinality") {
            for (const auto& annotation : splitString(value, ',')) {
                const auto separator = annotation.rfind('=');
                if (separator == std::string::npos || separator == 0 ||
                        separator == annotation.length() - 1) {
                    throw std::invalid_argument("invalid magic-cardinality annotation: " + annotation);
                }

                std::size_t parsedCharacters = 0;
                const auto cardinalityText = annotation.substr(separator + 1);
                if (!std::all_of(cardinalityText.begin(), cardinalityText.end(),
                            [](unsigned char c) { return std::isdigit(c); })) {
                    throw std::invalid_argument("invalid magic-cardinality annotation: " + annotation);
                }
                const auto cardinality = std::stoull(cardinalityText, &parsedCharacters);
                if (parsedCharacters != annotation.length() - separator - 1 ||
                        cardinality > std::numeric_limits<std::size_t>::max()) {
                    throw std::invalid_argument("invalid magic-cardinality annotation: " + annotation);
                }
                annotatedCardinalities[annotation.substr(0, separator)] =
                        static_cast<std::size_t>(cardinality);
            }
        } else if (key == "magic-distinct") {
            for (const auto& annotation : splitString(value, ',')) {
                const auto assignment = annotation.rfind('=');
                const auto fieldSeparator = annotation.rfind(':', assignment);
                if (assignment == std::string::npos || fieldSeparator == std::string::npos ||
                        fieldSeparator == 0 || fieldSeparator == assignment - 1 ||
                        assignment == annotation.length() - 1) {
                    throw std::invalid_argument("invalid magic-distinct annotation: " + annotation);
                }

                const auto fieldText = annotation.substr(fieldSeparator + 1, assignment - fieldSeparator - 1);
                if (!std::all_of(fieldText.begin(), fieldText.end(),
                            [](unsigned char c) { return std::isdigit(c); })) {
                    throw std::invalid_argument("invalid magic-distinct annotation: " + annotation);
                }
                const auto fieldIndex = std::stoull(fieldText);
                if (fieldIndex > std::numeric_limits<std::size_t>::max()) {
                    throw std::invalid_argument("invalid magic-distinct annotation: " + annotation);
                }

                std::size_t parsedCharacters = 0;
                const auto distinctText = annotation.substr(assignment + 1);
                const auto distinctValues = std::stod(distinctText, &parsedCharacters);
                if (parsedCharacters != distinctText.length() || !std::isfinite(distinctValues) ||
                        distinctValues <= 0) {
                    throw std::invalid_argument("invalid magic-distinct annotation: " + annotation);
                }
                annotatedDistinctValues[annotation.substr(0, fieldSeparator)]
                                       [static_cast<std::size_t>(fieldIndex)] = distinctValues;
            }
        } else if (key == "magic-fanout") {
            for (const auto& annotation : splitString(value, ',')) {
                const auto assignment = annotation.rfind('=');
                const auto fieldSeparator = annotation.rfind(':', assignment);
                if (assignment == std::string::npos || fieldSeparator == std::string::npos ||
                        fieldSeparator == 0 || fieldSeparator == assignment - 1 ||
                        assignment == annotation.length() - 1) {
                    throw std::invalid_argument("invalid magic-fanout annotation: " + annotation);
                }

                std::set<std::size_t> fields;
                for (const auto& field : splitString(
                             annotation.substr(fieldSeparator + 1, assignment - fieldSeparator - 1), '+')) {
                    if (field.empty() || !std::all_of(field.begin(), field.end(),
                                                 [](unsigned char c) { return std::isdigit(c); })) {
                        throw std::invalid_argument("invalid magic-fanout annotation: " + annotation);
                    }
                    const auto fieldIndex = std::stoull(field);
                    if (fieldIndex > std::numeric_limits<std::size_t>::max()) {
                        throw std::invalid_argument("invalid magic-fanout annotation: " + annotation);
                    }
                    fields.insert(static_cast<std::size_t>(fieldIndex));
                }

                std::size_t parsedCharacters = 0;
                const auto fanoutText = annotation.substr(assignment + 1);
                const auto fanout = std::stod(fanoutText, &parsedCharacters);
                if (parsedCharacters != fanoutText.length() || !std::isfinite(fanout) || fanout < 0) {
                    throw std::invalid_argument("invalid magic-fanout annotation: " + annotation);
                }
                annotatedFanouts[annotation.substr(0, fieldSeparator)][fields] = fanout;
            }
        }
    }
}

std::string MagicSetSipsCostModel::getAnnotationName(const QualifiedName& name) {
    auto qualifiers = name.getQualifiers();
    if (!qualifiers.empty()) {
        const auto& last = qualifiers.back();
        if (last.size() >= 3 && last.front() == '{' && last.back() == '}') {
            qualifiers.pop_back();
        }
    }

    if (!qualifiers.empty() && qualifiers.front() != "@magic") {
        while (!qualifiers.empty() &&
                (qualifiers.front() == "@neglabel" || qualifiers.front().find("@poscopy_") == 0)) {
            qualifiers.erase(qualifiers.begin());
        }
    }

    std::string result;
    for (const auto& qualifier : qualifiers) {
        if (!result.empty()) result += ".";
        result += qualifier;
    }
    return result;
}

std::optional<std::size_t> MagicSetSipsCostModel::getAnnotatedCardinality(const QualifiedName& name) const {
    const auto annotation = annotatedCardinalities.find(getAnnotationName(name));
    return annotation == annotatedCardinalities.end() ? std::nullopt
                                                      : std::optional<std::size_t>(annotation->second);
}

std::optional<std::size_t> MagicSetSipsCostModel::getFactOnlyCardinality(const QualifiedName& name) const {
    const auto clauses = program.getClauses(name);
    if (clauses.empty()) return std::nullopt;

    auto isKnownFact = [](const Clause* clause) {
        if (clause->getBodyLiterals().empty()) return true;

        std::set<std::string> assignedVariables;
        for (const auto* lit : clause->getBodyLiterals()) {
            const auto* constraint = as<BinaryConstraint>(lit);
            if (constraint == nullptr || !isEqConstraint(constraint->getBaseOperator())) return false;

            const auto* lhsVariable = as<ast::Variable>(constraint->getLHS());
            const auto* rhsVariable = as<ast::Variable>(constraint->getRHS());
            const bool lhsAssignment = lhsVariable != nullptr && isA<Constant>(constraint->getRHS());
            const bool rhsAssignment = rhsVariable != nullptr && isA<Constant>(constraint->getLHS());
            if (lhsAssignment == rhsAssignment) return false;

            const auto& variableName = lhsAssignment ? lhsVariable->getName() : rhsVariable->getName();
            if (!assignedVariables.insert(variableName).second) return false;
        }

        for (const auto* arg : clause->getHead()->getArguments()) {
            if (const auto* variable = as<ast::Variable>(arg)) {
                if (!contains(assignedVariables, variable->getName())) return false;
            } else if (!isA<Constant>(arg)) {
                return false;
            }
        }
        return true;
    };

    if (!std::all_of(clauses.begin(), clauses.end(), isKnownFact)) {
        return std::nullopt;
    }
    return clauses.size();
}

std::optional<double> MagicSetSipsCostModel::getAnnotatedDistinctValues(
        const Atom& atom, const BindingStore& bindings) const {
    const auto relationAnnotations = annotatedDistinctValues.find(getAnnotationName(atom.getQualifiedName()));
    if (relationAnnotations == annotatedDistinctValues.end()) return std::nullopt;

    std::optional<double> result;
    const auto arguments = atom.getArguments();
    for (std::size_t i = 0; i < arguments.size(); i++) {
        const auto annotation = relationAnnotations->second.find(i);
        if (bindings.isBound(arguments[i]) && annotation != relationAnnotations->second.end()) {
            result = std::max(result.value_or(annotation->second), annotation->second);
        }
    }
    return result;
}

std::optional<double> MagicSetSipsCostModel::getAnnotatedFanout(
        const Atom& atom, const BindingStore& bindings) const {
    const auto relationAnnotations = annotatedFanouts.find(getAnnotationName(atom.getQualifiedName()));
    if (relationAnnotations == annotatedFanouts.end()) return std::nullopt;

    std::set<std::size_t> boundFields;
    const auto arguments = atom.getArguments();
    for (std::size_t i = 0; i < arguments.size(); i++) {
        if (bindings.isBound(arguments[i])) boundFields.insert(i);
    }

    std::optional<double> result;
    for (const auto& [annotatedFields, fanout] : relationAnnotations->second) {
        if (std::includes(
                    boundFields.begin(), boundFields.end(), annotatedFields.begin(), annotatedFields.end())) {
            result = std::min(result.value_or(fanout), fanout);
        }
    }
    return result;
}

std::optional<double> MagicSetSipsCostModel::estimateCardinality(const QualifiedName& name) const {
    const auto annotatedCardinality = getAnnotatedCardinality(name);
    std::optional<double> cardinality =
            annotatedCardinality.has_value() ? *annotatedCardinality : std::optional<double>();
    const auto& qualifiers = name.getQualifiers();
    const bool magicRelation = !qualifiers.empty() && qualifiers.front() == "@magic";
    if (!magicRelation) {
        const auto externalCardinality = externalCardinalities.find(getAnnotationName(name));
        if (externalCardinality != externalCardinalities.end()) {
            cardinality =
                    std::min(cardinality.value_or(externalCardinality->second), externalCardinality->second);
        }
        const auto* relation = program.getRelation(name);
        if (relation != nullptr) {
            const auto inputFactCardinality = getInputFactCardinality(program, *relation);
            if (inputFactCardinality.has_value()) {
                const auto inputFactEstimate = static_cast<double>(*inputFactCardinality);
                cardinality = std::min(cardinality.value_or(inputFactEstimate), inputFactEstimate);
            }
        }
    }
    const auto factOnlyCardinality = getFactOnlyCardinality(name);
    if (factOnlyCardinality.has_value()) {
        const auto factOnlyEstimate = static_cast<double>(*factOnlyCardinality);
        cardinality = std::min(cardinality.value_or(factOnlyEstimate), factOnlyEstimate);
    }
    return cardinality;
}

std::optional<double> MagicSetSipsCostModel::estimateAdornment(
        const QualifiedName& name, std::size_t arity, const std::string& adornmentMarker) const {
    assert((adornmentMarker.empty() || adornmentMarker.length() == arity) &&
            "adornment marker should correspond to relation arity");

    auto cardinality = estimateCardinality(name);
    std::set<std::size_t> boundFields;
    for (std::size_t i = 0; i < adornmentMarker.length(); i++) {
        if (adornmentMarker[i] == 'b') boundFields.insert(i);
    }

    const auto annotationName = getAnnotationName(name);
    const auto relationDistinctValues = annotatedDistinctValues.find(annotationName);
    if (cardinality.has_value() && relationDistinctValues != annotatedDistinctValues.end()) {
        std::optional<double> distinctValues;
        for (const auto field : boundFields) {
            const auto annotation = relationDistinctValues->second.find(field);
            if (annotation != relationDistinctValues->second.end()) {
                distinctValues = std::max(distinctValues.value_or(annotation->second), annotation->second);
            }
        }
        if (distinctValues.has_value()) {
            cardinality = *cardinality / *distinctValues;
        }
    }

    const auto relationFanouts = annotatedFanouts.find(annotationName);
    if (relationFanouts != annotatedFanouts.end()) {
        std::optional<double> fanout;
        for (const auto& [annotatedFields, annotatedFanout] : relationFanouts->second) {
            if (std::includes(boundFields.begin(), boundFields.end(), annotatedFields.begin(),
                        annotatedFields.end())) {
                fanout = std::min(fanout.value_or(annotatedFanout), annotatedFanout);
            }
        }
        if (fanout.has_value()) {
            cardinality = std::min(cardinality.value_or(*fanout), *fanout);
        }
    }

    if (boundFields.size() == arity) {
        cardinality = std::min(cardinality.value_or(1), 1.0);
    }
    return cardinality;
}

bool MagicSetSipsCostModel::hasBindingSensitiveAdornmentEstimate(
        const QualifiedName& name, std::size_t arity, const std::string& adornmentMarker) const {
    assert((adornmentMarker.empty() || adornmentMarker.length() == arity) &&
            "adornment marker should correspond to relation arity");

    std::set<std::size_t> boundFields;
    for (std::size_t i = 0; i < adornmentMarker.length(); i++) {
        if (adornmentMarker[i] == 'b') boundFields.insert(i);
    }
    if (boundFields.size() == arity) return true;

    const auto annotationName = getAnnotationName(name);
    const auto relationDistinctValues = annotatedDistinctValues.find(annotationName);
    if (estimateCardinality(name).has_value() && relationDistinctValues != annotatedDistinctValues.end()) {
        for (const auto field : boundFields) {
            if (relationDistinctValues->second.find(field) != relationDistinctValues->second.end()) {
                return true;
            }
        }
    }

    const auto relationFanouts = annotatedFanouts.find(annotationName);
    if (relationFanouts != annotatedFanouts.end()) {
        for (const auto& annotation : relationFanouts->second) {
            const auto& annotatedFields = annotation.first;
            if (std::includes(boundFields.begin(), boundFields.end(), annotatedFields.begin(),
                        annotatedFields.end())) {
                return true;
            }
        }
    }
    return false;
}

MagicSetSipsCostModel::Estimate MagicSetSipsCostModel::estimate(
        const Atom& atom, const BindingStore& bindings) const {
    const auto arity = atom.getArity();
    const auto numBound = bindings.numBoundArguments(&atom);
    auto cardinality = estimateCardinality(atom.getQualifiedName());
    const auto distinctValues = getAnnotatedDistinctValues(atom, bindings);
    if (cardinality.has_value() && distinctValues.has_value()) {
        cardinality = *cardinality / *distinctValues;
    }
    const auto fanout = getAnnotatedFanout(atom, bindings);
    if (fanout.has_value()) {
        cardinality = std::min(cardinality.value_or(*fanout), *fanout);
    }
    if (arity == numBound) {
        cardinality = std::min(cardinality.value_or(1), 1.0);
    }
    const auto boundRatio = arity == 0 ? 1.0 : static_cast<double>(numBound) / arity;
    return {cardinality, boundRatio};
}

bool MagicSetSipsCostModel::isBetter(const Atom& lhs, const Atom& rhs, const BindingStore& bindings) const {
    const auto lhsEstimate = estimate(lhs, bindings);
    const auto rhsEstimate = estimate(rhs, bindings);
    if (lhsEstimate.cardinality.has_value() && rhsEstimate.cardinality.has_value() &&
            lhsEstimate.cardinality != rhsEstimate.cardinality) {
        return *lhsEstimate.cardinality < *rhsEstimate.cardinality;
    }
    return lhsEstimate.boundRatio > rhsEstimate.boundRatio;
}

bool MagicSetSipsCostModel::isKnownNonEmptyFactOnly(const QualifiedName& name) const {
    const auto cardinality = getFactOnlyCardinality(name);
    return cardinality.has_value() && *cardinality > 0;
}

namespace {
constexpr double MAX_ESTIMATED_PLAN_COST = 1.0e18;

double addPlanCost(double lhs, double rhs) {
    if (lhs >= MAX_ESTIMATED_PLAN_COST - rhs) return MAX_ESTIMATED_PLAN_COST;
    return lhs + rhs;
}

double multiplyPlanCost(double lhs, double rhs) {
    if (lhs == 0 || rhs == 0) return 0;
    if (lhs >= MAX_ESTIMATED_PLAN_COST / rhs) return MAX_ESTIMATED_PLAN_COST;
    return lhs * rhs;
}

bool isMagicRelation(const QualifiedName& name) {
    const auto& qualifiers = name.getQualifiers();
    return !qualifiers.empty() && qualifiers.front() == "@magic";
}

bool costFallbackDisabled(const Program& program) {
    for (const auto& pragma : program.getPragmaDirectives()) {
        const auto& [key, value] = pragma->getkvp();
        if (key == "magic-cost-fallback" && value == "off") {
            return true;
        }
    }
    return false;
}

bool hasAnnotatedCostStatistics(const Program& program) {
    for (const auto& pragma : program.getPragmaDirectives()) {
        const auto& key = pragma->getkvp().first;
        if (key == "magic-cardinality" || key == "magic-distinct" || key == "magic-fanout") {
            return true;
        }
    }
    return false;
}

bool hasInputRelations(TranslationUnit& translationUnit) {
    const auto& ioTypes = translationUnit.getAnalysis<analysis::IOTypeAnalysis>();
    for (const auto* relation : translationUnit.getProgram().getRelations()) {
        if (ioTypes.isInput(relation)) return true;
    }
    return false;
}

OrderedQualifiedNameSet getRelationNames(const Program& program) {
    OrderedQualifiedNameSet result;
    for (const auto* relation : program.getRelations()) {
        result.insert(relation->getQualifiedName());
    }
    return result;
}

std::map<std::string, double> getProfileCardinalities(TranslationUnit& translationUnit) {
    std::map<std::string, double> result;
    if (!translationUnit.global().config().has("auto-schedule")) return result;

    const auto& profileUse = translationUnit.getAnalysis<analysis::ProfileUseAnalysis>();
    for (const auto* relation : translationUnit.getProgram().getRelations()) {
        const auto& name = relation->getQualifiedName();
        if (profileUse.hasRelationSize(name)) {
            result[name.toString()] = static_cast<double>(profileUse.getRelationSize(name));
        }
    }
    return result;
}

class MagicSetProgramCostModel {
public:
    struct ProgramEstimate {
        double work;
        double materializedCardinality;
    };

    struct ClauseEstimate {
        double outputCardinality;
        double work;
    };

    using Cardinalities = OrderedQualifiedNameMap<double>;
    using RelationGraphs = OrderedQualifiedNameMap<MagicSetCostGraph>;

    struct CostState {
        Cardinalities cardinalities;
        RelationGraphs relationGraphs;
    };

    MagicSetProgramCostModel(const Program& program, const OrderedQualifiedNameSet& sourceRelations,
            std::map<std::string, double> relationCardinalities)
            : program(program), sourceRelations(sourceRelations),
              atomCostModel(program, std::move(relationCardinalities)) {}

    std::optional<ProgramEstimate> estimate() const {
        const auto* costState = getCostState();
        if (costState == nullptr) {
            return std::nullopt;
        }

        double materializedCardinality = 0;
        for (const auto* relation : program.getRelations()) {
            const auto cardinality = costState->cardinalities.find(relation->getQualifiedName());
            if (cardinality == costState->cardinalities.end()) return std::nullopt;
            double relationCardinality = cardinality->second;
            const auto relationGraph = costState->relationGraphs.find(relation->getQualifiedName());
            if (relationGraph != costState->relationGraphs.end()) {
                const auto graphEstimate = relationGraph->second.estimateSize();
                if (graphEstimate.has_value()) {
                    relationCardinality = std::min(relationCardinality, *graphEstimate);
                }
            }
            materializedCardinality = addPlanCost(materializedCardinality, relationCardinality);
        }

        double total = 0;
        for (const auto* clause : program.getClauses()) {
            const auto clauseEstimate =
                    estimateClause(*clause, costState->cardinalities, &costState->relationGraphs);
            if (!clauseEstimate.has_value()) return std::nullopt;
            total = addPlanCost(total, clauseEstimate->work);
        }
        return ProgramEstimate{total, materializedCardinality};
    }

    std::optional<double> estimateAdornmentWithGraph(
            const QualifiedName& name, std::size_t arity, const std::string& adornmentMarker) const {
        assert((adornmentMarker.empty() || adornmentMarker.length() == arity) &&
                "adornment marker should correspond to relation arity");

        const auto* costState = getCostState();
        if (costState == nullptr) return std::nullopt;

        const auto relationGraph = costState->relationGraphs.find(name);
        if (relationGraph == costState->relationGraphs.end()) return std::nullopt;

        auto boundGraph = relationGraph->second;
        for (std::size_t i = 0; i < adornmentMarker.length(); i++) {
            if (adornmentMarker[i] == 'b') boundGraph.selectConstantEquality(std::to_string(i));
        }
        return boundGraph.estimateSize();
    }

    std::optional<double> estimateAccessInContext(const Atom& atom, const Clause& clause,
            const Atom* headMagicAtom, const std::vector<const Atom*>& context) const {
        std::set<std::string> initiallyBoundVariables;
        if (headMagicAtom != nullptr) {
            visit(*headMagicAtom,
                    [&](const ast::Variable& var) { initiallyBoundVariables.insert(var.getName()); });
        }
        return estimateAccessInContext(atom, clause, initiallyBoundVariables, context);
    }

    std::optional<double> estimateAccessInContext(const Atom& atom, const Clause& clause,
            const std::set<std::string>& initiallyBoundVariables,
            const std::vector<const Atom*>& context) const {
        const auto* costState = getCostState();
        if (costState == nullptr) return std::nullopt;

        BindingStore variableBindings(&clause);
        for (const auto& variable : initiallyBoundVariables) {
            variableBindings.bindVariableWeakly(variable);
        }
        visit(context,
                [&](const ast::Variable& var) { variableBindings.bindVariableStrongly(var.getName()); });
        return estimateAccess(atom, variableBindings, costState->cardinalities, &costState->relationGraphs);
    }

private:
    const CostState* getCostState() const {
        if (cachedCostState.has_value()) return &*cachedCostState;

        auto cardinalities = inferCardinalities();
        if (!cardinalities.has_value()) return nullptr;
        auto relationGraphs = inferRelationGraphs(*cardinalities);
        if (!relationGraphs.has_value()) return nullptr;

        cachedCostState = CostState{std::move(*cardinalities), std::move(*relationGraphs)};
        return &*cachedCostState;
    }

    std::optional<double> estimateAccess(const Atom& atom, const BindingStore& bindings,
            const Cardinalities& cardinalities, const RelationGraphs* relationGraphs = nullptr) const {
        auto accessCardinality = atomCostModel.estimate(atom, bindings).cardinality;
        const auto relationCardinality = cardinalities.find(atom.getQualifiedName());
        if (relationCardinality != cardinalities.end()) {
            accessCardinality = std::min(
                    accessCardinality.value_or(relationCardinality->second), relationCardinality->second);
        }
        const auto atomGraph = estimateAtomGraph(atom, cardinalities, relationGraphs);
        if (atomGraph.has_value()) {
            auto boundGraph = *atomGraph;
            visit(atom, [&](const ast::Variable& var) {
                if (bindings.isBound(var.getName())) boundGraph.selectConstantEquality(var.getName());
            });
            const auto graphEstimate = boundGraph.estimateSize();
            if (graphEstimate.has_value()) {
                accessCardinality = std::min(accessCardinality.value_or(*graphEstimate), *graphEstimate);
            }
        }
        return accessCardinality;
    }

    std::optional<ClauseEstimate> estimateClause(const Clause& clause, const Cardinalities& cardinalities,
            const RelationGraphs* relationGraphs = nullptr) const {
        if (visitExists(clause, [](const Aggregator&) { return true; })) return std::nullopt;

        BindingStore bindings(&clause);
        double outputCardinality = 1;
        double work = 0;
        for (const auto* literal : clause.getBodyLiterals()) {
            if (const auto* atom = as<Atom>(literal)) {
                const auto accessCardinality = estimateAccess(*atom, bindings, cardinalities, relationGraphs);
                if (!accessCardinality.has_value()) return std::nullopt;

                outputCardinality = multiplyPlanCost(outputCardinality, *accessCardinality);
                work = addPlanCost(work, outputCardinality);
                visit(*atom, [&](const ast::Variable& var) { bindings.bindVariableStrongly(var.getName()); });
            } else if (const auto* negation = as<Negation>(literal)) {
                const auto accessCardinality =
                        estimateAccess(*negation->getAtom(), bindings, cardinalities, relationGraphs);
                if (!accessCardinality.has_value()) return std::nullopt;
                work = addPlanCost(work, multiplyPlanCost(outputCardinality, *accessCardinality));
            }
        }
        const auto graphOutputEstimate =
                estimateClauseOutputCardinality(clause, cardinalities, relationGraphs);
        if (graphOutputEstimate.has_value()) {
            outputCardinality = std::min(outputCardinality, *graphOutputEstimate);
        }
        return ClauseEstimate{outputCardinality, addPlanCost(work, outputCardinality)};
    }

    std::optional<MagicSetCostGraph> estimateAtomGraph(const Atom& atom, const Cardinalities& cardinalities,
            const RelationGraphs* relationGraphs = nullptr) const {
        if (relationGraphs != nullptr) {
            const auto relationGraph = relationGraphs->find(atom.getQualifiedName());
            if (relationGraph != relationGraphs->end()) {
                std::map<std::string, std::string> fieldMap;
                std::set<std::string> atomVariables;
                const auto& arguments = atom.getArguments();
                for (std::size_t i = 0; i < arguments.size(); i++) {
                    const auto* variable = as<ast::Variable>(arguments[i]);
                    if (variable == nullptr) continue;
                    fieldMap[std::to_string(i)] = variable->getName();
                    atomVariables.insert(variable->getName());
                }
                return relationGraph->second.renameFields(fieldMap).project(atomVariables);
            }
        }

        const auto relationCardinality = cardinalities.find(atom.getQualifiedName());
        if (relationCardinality == cardinalities.end()) return std::nullopt;

        MagicSetCostGraph result;
        result.setCardinalityCap(relationCardinality->second);
        for (const auto* arg : atom.getArguments()) {
            if (const auto* variable = as<ast::Variable>(arg)) {
                const auto field = variable->getName();
                const auto previousSize = result.getColumnSize(field);
                result.setColumnSize(field, previousSize.has_value()
                                                    ? std::min(*previousSize, relationCardinality->second)
                                                    : relationCardinality->second);
            }
        }
        return result;
    }

    static void applyConstraintToGraph(MagicSetCostGraph& graph, const BinaryConstraint& constraint) {
        if (!isEqConstraint(constraint.getBaseOperator())) return;

        const auto* lhsVariable = as<ast::Variable>(constraint.getLHS());
        const auto* rhsVariable = as<ast::Variable>(constraint.getRHS());
        if (lhsVariable != nullptr && rhsVariable != nullptr) {
            graph.selectFieldEquality(lhsVariable->getName(), rhsVariable->getName());
        } else if (lhsVariable != nullptr && isA<Constant>(constraint.getRHS())) {
            graph.selectConstantEquality(lhsVariable->getName());
        } else if (rhsVariable != nullptr && isA<Constant>(constraint.getLHS())) {
            graph.selectConstantEquality(rhsVariable->getName());
        }
    }

    std::optional<std::vector<std::vector<std::string>>> getConstantFactRows(const Relation& relation) const {
        const auto clauses = program.getClauses(relation.getQualifiedName());
        if (clauses.empty()) return getInputFactRows(program, relation);

        std::vector<std::vector<std::string>> rows;
        for (const auto* clause : clauses) {
            std::map<std::string, std::string> assignments;
            for (const auto* literal : clause->getBodyLiterals()) {
                const auto* constraint = as<BinaryConstraint>(literal);
                if (constraint == nullptr || !isEqConstraint(constraint->getBaseOperator())) {
                    return std::nullopt;
                }

                const auto* lhsVariable = as<ast::Variable>(constraint->getLHS());
                const auto* rhsVariable = as<ast::Variable>(constraint->getRHS());
                const auto* lhsConstant = as<Constant>(constraint->getLHS());
                const auto* rhsConstant = as<Constant>(constraint->getRHS());
                if (lhsVariable != nullptr && rhsConstant != nullptr) {
                    assignments[lhsVariable->getName()] = toString(*rhsConstant);
                } else if (rhsVariable != nullptr && lhsConstant != nullptr) {
                    assignments[rhsVariable->getName()] = toString(*lhsConstant);
                } else {
                    return std::nullopt;
                }
            }

            std::vector<std::string> row;
            for (const auto* arg : clause->getHead()->getArguments()) {
                if (const auto* constant = as<Constant>(arg)) {
                    row.push_back(toString(*constant));
                } else if (const auto* variable = as<ast::Variable>(arg)) {
                    const auto assignment = assignments.find(variable->getName());
                    if (assignment == assignments.end()) return std::nullopt;
                    row.push_back(assignment->second);
                } else {
                    return std::nullopt;
                }
            }
            rows.push_back(std::move(row));
        }
        return rows;
    }

    MagicSetCostGraph createRelationGraph(const Relation& relation, double cardinality) const {
        MagicSetCostGraph result;
        result.setCardinalityCap(cardinality);
        const auto factRows = getConstantFactRows(relation);
        if (!factRows.has_value()) {
            for (std::size_t i = 0; i < relation.getArity(); i++) {
                result.setColumnSize(std::to_string(i), cardinality);
            }
            return result;
        }

        result.setCardinalityCap(static_cast<double>(factRows->size()));
        for (std::size_t i = 0; i < relation.getArity(); i++) {
            std::set<std::string> distinctValues;
            for (const auto& row : *factRows) {
                if (i < row.size()) distinctValues.insert(row[i]);
            }
            result.setColumnSize(std::to_string(i), static_cast<double>(distinctValues.size()));
        }

        for (std::size_t i = 0; i < relation.getArity(); i++) {
            for (std::size_t j = 0; j < relation.getArity(); j++) {
                if (i == j) continue;

                std::map<std::string, std::set<std::string>> image;
                bool equalColumns = !factRows->empty();
                for (const auto& row : *factRows) {
                    if (i >= row.size() || j >= row.size()) continue;
                    image[row[i]].insert(row[j]);
                    equalColumns &= row[i] == row[j];
                }
                if (image.empty()) continue;
                double totalFanout = 0;
                for (const auto& [_, values] : image) {
                    totalFanout += values.size();
                }
                result.addDependency(std::to_string(i), std::to_string(j), totalFanout / image.size());
                if (equalColumns) result.selectFieldEquality(std::to_string(i), std::to_string(j));
            }
        }
        return result;
    }

    std::optional<MagicSetCostGraph> estimateClauseOutputGraph(const Clause& clause,
            const Cardinalities& cardinalities, const RelationGraphs* relationGraphs = nullptr) const {
        std::optional<MagicSetCostGraph> bodyGraph;
        for (const auto* literal : clause.getBodyLiterals()) {
            if (const auto* atom = as<Atom>(literal)) {
                const auto atomGraph = estimateAtomGraph(*atom, cardinalities, relationGraphs);
                if (!atomGraph.has_value()) return std::nullopt;
                bodyGraph = bodyGraph.has_value() ? MagicSetCostGraph::conjunction(*bodyGraph, *atomGraph)
                                                  : atomGraph;
            } else if (const auto* constraint = as<BinaryConstraint>(literal)) {
                if (bodyGraph.has_value()) applyConstraintToGraph(*bodyGraph, *constraint);
            }
        }
        if (!bodyGraph.has_value()) {
            MagicSetCostGraph factGraph;
            factGraph.setCardinalityCap(1);
            for (std::size_t i = 0; i < clause.getHead()->getArity(); i++) {
                factGraph.setColumnSize(std::to_string(i), 1);
            }
            return factGraph;
        }

        std::set<std::string> headVariables;
        visit(*clause.getHead(), [&](const ast::Variable& var) { headVariables.insert(var.getName()); });
        const auto projectedBody = bodyGraph->project(headVariables);

        MagicSetCostGraph outputGraph;
        const auto& headArguments = clause.getHead()->getArguments();
        for (std::size_t i = 0; i < headArguments.size(); i++) {
            const auto field = std::to_string(i);
            if (const auto* variable = as<ast::Variable>(headArguments[i])) {
                const auto size = projectedBody.getColumnSize(variable->getName());
                if (size.has_value()) outputGraph.setColumnSize(field, *size);
            } else if (isA<Constant>(headArguments[i])) {
                outputGraph.setColumnSize(field, 1);
            }
        }

        for (std::size_t i = 0; i < headArguments.size(); i++) {
            const auto* lhs = as<ast::Variable>(headArguments[i]);
            if (lhs == nullptr) continue;
            for (std::size_t j = 0; j < headArguments.size(); j++) {
                const auto* rhs = as<ast::Variable>(headArguments[j]);
                if (rhs == nullptr || i == j) continue;
                if (lhs->getName() == rhs->getName()) {
                    outputGraph.selectFieldEquality(std::to_string(i), std::to_string(j));
                    continue;
                }
                const auto dependency = projectedBody.getDependency(lhs->getName(), rhs->getName());
                if (dependency.has_value()) {
                    outputGraph.addDependency(std::to_string(i), std::to_string(j), *dependency);
                }
            }
        }
        const auto cap = projectedBody.estimateSize();
        if (cap.has_value()) outputGraph.setCardinalityCap(*cap);
        return outputGraph;
    }

    std::optional<double> estimateClauseOutputCardinality(const Clause& clause,
            const Cardinalities& cardinalities, const RelationGraphs* relationGraphs = nullptr) const {
        const auto outputGraph = estimateClauseOutputGraph(clause, cardinalities, relationGraphs);
        if (!outputGraph.has_value()) return std::nullopt;
        return outputGraph->estimateSize();
    }

    std::optional<RelationGraphs> inferRelationGraphs(const Cardinalities& cardinalities) const {
        RelationGraphs relationGraphs;
        OrderedQualifiedNameSet fixedRelations;

        for (const auto* relation : program.getRelations()) {
            const auto& name = relation->getQualifiedName();
            const auto cardinality = cardinalities.find(name);
            if (cardinality == cardinalities.end()) continue;
            if (program.getClauses(name).empty() || getConstantFactRows(*relation).has_value()) {
                relationGraphs[name] = createRelationGraph(*relation, cardinality->second);
                fixedRelations.insert(name);
            }
        }

        const auto maxIterations = std::max<std::size_t>(1, program.getRelations().size() * 2);
        for (std::size_t iteration = 0; iteration < maxIterations; iteration++) {
            bool changed = false;
            for (const auto* relation : program.getRelations()) {
                const auto& name = relation->getQualifiedName();
                if (contains(fixedRelations, name)) continue;

                const auto clauses = program.getClauses(name);
                if (clauses.empty()) continue;

                std::optional<MagicSetCostGraph> derivedGraph;
                bool complete = true;
                for (const auto* clause : clauses) {
                    const auto clauseGraph =
                            estimateClauseOutputGraph(*clause, cardinalities, &relationGraphs);
                    if (!clauseGraph.has_value()) {
                        complete = false;
                        break;
                    }
                    derivedGraph = derivedGraph.has_value()
                                           ? MagicSetCostGraph::setUnion(*derivedGraph, *clauseGraph)
                                           : clauseGraph;
                }
                if (!complete || !derivedGraph.has_value()) continue;

                if (relation->getArity() == 0) {
                    derivedGraph->setCardinalityCap(1);
                }
                const auto cardinality = cardinalities.find(name);
                if (cardinality != cardinalities.end()) {
                    derivedGraph->setCardinalityCap(cardinality->second);
                }

                const auto previous = relationGraphs.find(name);
                if (previous != relationGraphs.end()) {
                    *derivedGraph = MagicSetCostGraph::widen(
                            previous->second, *derivedGraph, MAX_ESTIMATED_PLAN_COST);
                }
                if (previous == relationGraphs.end() ||
                        !previous->second.approximatelyEquals(*derivedGraph)) {
                    relationGraphs[name] = *derivedGraph;
                    changed = true;
                }
            }
            if (!changed) return relationGraphs;
        }
        return relationGraphs;
    }

    std::optional<Cardinalities> inferCardinalities() const {
        Cardinalities cardinalities;
        OrderedQualifiedNameSet fixedRelations;
        for (const auto* relation : program.getRelations()) {
            const auto& name = relation->getQualifiedName();
            if (!contains(sourceRelations, name)) continue;
            const auto cardinality = atomCostModel.estimateCardinality(name);
            if (cardinality.has_value()) {
                cardinalities[name] = *cardinality;
                fixedRelations.insert(name);
            }
        }

        const auto maxIterations = std::max<std::size_t>(1, program.getRelations().size() * 2);
        for (std::size_t iteration = 0; iteration < maxIterations; iteration++) {
            bool changed = false;
            for (const auto* relation : program.getRelations()) {
                const auto& name = relation->getQualifiedName();
                if (contains(fixedRelations, name)) continue;

                const auto clauses = program.getClauses(name);
                if (clauses.empty()) continue;

                double derivedCardinality = 0;
                bool complete = true;
                for (const auto* clause : clauses) {
                    const auto clauseEstimate = estimateClause(*clause, cardinalities);
                    if (!clauseEstimate.has_value()) {
                        complete = false;
                        break;
                    }
                    derivedCardinality = addPlanCost(derivedCardinality, clauseEstimate->outputCardinality);
                }
                if (!complete) continue;

                if (relation->getArity() == 0) {
                    derivedCardinality = std::min(derivedCardinality, 1.0);
                }

                if (!isMagicRelation(name)) {
                    const auto cap = atomCostModel.estimateCardinality(name);
                    if (cap.has_value()) derivedCardinality = std::min(derivedCardinality, *cap);
                }

                const auto previous = cardinalities.find(name);
                if (previous == cardinalities.end() || previous->second != derivedCardinality) {
                    cardinalities[name] = derivedCardinality;
                    changed = true;
                }
            }
            if (!changed) return cardinalities;
        }
        return std::nullopt;
    }

    const Program& program;
    const OrderedQualifiedNameSet& sourceRelations;
    const MagicSetSipsCostModel atomCostModel;
    mutable std::optional<CostState> cachedCostState;
};
}  // namespace

MagicSetSipsPlan::MagicSetSipsPlan(const Clause& clause) : MagicSetSipsPlan(createFromClauseOrder(clause)) {}

MagicSetSipsPlan MagicSetSipsPlan::createFromClauseOrder(
        const Clause& clause, const std::string& headAdornment) {
    MagicSetSipsPlan plan;
    std::vector<const Atom*> predecessors;
    std::set<std::string> boundVariables;
    const auto& headArgs = clause.getHead()->getArguments();
    assert((headAdornment == "" || headArgs.size() == headAdornment.length()) &&
            "adornment marker should correspond to head atom variables");
    for (std::size_t i = 0; i < headAdornment.length(); i++) {
        if (headAdornment[i] != 'b') continue;
        const auto* var = as<ast::Variable>(headArgs[i]);
        assert(var != nullptr && "expected only variables in head");
        boundVariables.insert(var->getName());
    }

    for (const auto* lit : clause.getBodyLiterals()) {
        plan.orderedLiterals.push_back(lit);
        if (const auto* atom = as<Atom>(lit)) {
            std::set<std::string> atomVariables;
            visit(*atom, [&](const ast::Variable& var) { atomVariables.insert(var.getName()); });
            std::vector<std::string> passedVariables;
            std::set_intersection(atomVariables.begin(), atomVariables.end(), boundVariables.begin(),
                    boundVariables.end(), std::back_inserter(passedVariables));
            plan.steps.push_back({atom, predecessors,
                    std::set<std::string>(passedVariables.begin(), passedVariables.end())});
            predecessors.push_back(atom);
            boundVariables.insert(atomVariables.begin(), atomVariables.end());
        }
    }
    return plan;
}

MagicSetSipsPlan MagicSetSipsPlan::createBindingAware(
        const Clause& clause, const std::string& headAdornment) {
    return create(clause, headAdornment, nullptr);
}

MagicSetSipsPlan MagicSetSipsPlan::createCostAware(
        const Program& program, const Clause& clause, const std::string& headAdornment) {
    MagicSetSipsPlan plan;
    BindingStore variableBindings(&clause);

    const auto& headArgs = clause.getHead()->getArguments();
    assert((headAdornment == "" || headArgs.size() == headAdornment.length()) &&
            "adornment marker should correspond to head atom variables");

    std::set<std::string> initiallyBoundVariables;
    for (std::size_t i = 0; i < headAdornment.length(); i++) {
        if (headAdornment[i] != 'b') continue;
        const auto* var = as<ast::Variable>(headArgs[i]);
        assert(var != nullptr && "expected only variables in head");
        variableBindings.bindVariableWeakly(var->getName());
        initiallyBoundVariables.insert(var->getName());
    }

    const MagicSetSipsCostModel fallbackCostModel(program);
    const auto relationNames = getRelationNames(program);
    const MagicSetProgramCostModel graphCostModel(program, relationNames, {});

    auto remainingAtoms = getBodyLiterals<Atom>(clause);
    std::vector<const Atom*> orderedAtoms;
    while (!remainingAtoms.empty()) {
        auto getBoundRatio = [&](const Atom* atom) {
            const auto arity = atom->getArguments().size();
            if (arity == 0) return 1.0;
            return static_cast<double>(variableBindings.numBoundArguments(atom)) / arity;
        };
        auto isBetter = [&](const Atom* lhs, const Atom* rhs) {
            const auto lhsEstimate = graphCostModel.estimateAccessInContext(
                    *lhs, clause, initiallyBoundVariables, orderedAtoms);
            const auto rhsEstimate = graphCostModel.estimateAccessInContext(
                    *rhs, clause, initiallyBoundVariables, orderedAtoms);
            if (lhsEstimate.has_value() && rhsEstimate.has_value() && lhsEstimate != rhsEstimate) {
                return *lhsEstimate < *rhsEstimate;
            }
            if (fallbackCostModel.estimate(*lhs, variableBindings).cardinality.has_value() ||
                    fallbackCostModel.estimate(*rhs, variableBindings).cardinality.has_value()) {
                return fallbackCostModel.isBetter(*lhs, *rhs, variableBindings);
            }
            return getBoundRatio(lhs) > getBoundRatio(rhs);
        };

        auto best = remainingAtoms.begin();
        for (auto it = std::next(best); it != remainingAtoms.end(); ++it) {
            if (isBetter(*it, *best)) best = it;
        }
        const auto* atom = *best;
        orderedAtoms.push_back(atom);
        visit(*atom, [&](const ast::Variable& var) { variableBindings.bindVariableStrongly(var.getName()); });
        remainingAtoms.erase(best);
    }

    std::size_t atomIndex = 0;
    for (const auto* lit : clause.getBodyLiterals()) {
        if (isA<Atom>(lit)) {
            plan.orderedLiterals.push_back(orderedAtoms.at(atomIndex++));
        } else {
            plan.orderedLiterals.push_back(lit);
        }
    }

    std::vector<const Atom*> predecessors;
    auto boundVariables = initiallyBoundVariables;
    for (const auto* atom : orderedAtoms) {
        std::set<std::string> atomVariables;
        visit(*atom, [&](const ast::Variable& var) { atomVariables.insert(var.getName()); });
        std::vector<std::string> passedVariables;
        std::set_intersection(atomVariables.begin(), atomVariables.end(), boundVariables.begin(),
                boundVariables.end(), std::back_inserter(passedVariables));
        plan.steps.push_back(
                {atom, predecessors, std::set<std::string>(passedVariables.begin(), passedVariables.end())});
        predecessors.push_back(atom);
        boundVariables.insert(atomVariables.begin(), atomVariables.end());
    }
    return plan;
}

MagicSetSipsPlan MagicSetSipsPlan::create(
        const Clause& clause, const std::string& headAdornment, const MagicSetSipsCostModel* costModel) {
    MagicSetSipsPlan plan;
    BindingStore variableBindings(&clause);

    const auto& headArgs = clause.getHead()->getArguments();
    assert((headAdornment == "" || headArgs.size() == headAdornment.length()) &&
            "adornment marker should correspond to head atom variables");
    for (std::size_t i = 0; i < headAdornment.length(); i++) {
        if (headAdornment[i] != 'b') continue;
        const auto* var = as<ast::Variable>(headArgs[i]);
        assert(var != nullptr && "expected only variables in head");
        variableBindings.bindVariableWeakly(var->getName());
    }

    auto remainingAtoms = getBodyLiterals<Atom>(clause);
    std::vector<const Atom*> orderedAtoms;
    while (!remainingAtoms.empty()) {
        auto getBoundRatio = [&](const Atom* atom) {
            const auto arity = atom->getArguments().size();
            if (arity == 0) return 1.0;
            return static_cast<double>(variableBindings.numBoundArguments(atom)) / arity;
        };
        auto isBetter = [&](const Atom* lhs, const Atom* rhs) {
            if (costModel != nullptr) return costModel->isBetter(*lhs, *rhs, variableBindings);
            return getBoundRatio(lhs) > getBoundRatio(rhs);
        };
        auto best = remainingAtoms.begin();
        for (auto it = std::next(best); it != remainingAtoms.end(); ++it) {
            if (isBetter(*it, *best)) best = it;
        }
        const auto* atom = *best;
        orderedAtoms.push_back(atom);
        visit(*atom, [&](const ast::Variable& var) { variableBindings.bindVariableStrongly(var.getName()); });
        remainingAtoms.erase(best);
    }

    std::size_t atomIndex = 0;
    for (const auto* lit : clause.getBodyLiterals()) {
        if (isA<Atom>(lit)) {
            plan.orderedLiterals.push_back(orderedAtoms.at(atomIndex++));
        } else {
            plan.orderedLiterals.push_back(lit);
        }
    }

    std::vector<const Atom*> predecessors;
    std::set<std::string> boundVariables;
    for (std::size_t i = 0; i < headAdornment.length(); i++) {
        if (headAdornment[i] != 'b') continue;
        const auto* var = as<ast::Variable>(headArgs[i]);
        assert(var != nullptr && "expected only variables in head");
        boundVariables.insert(var->getName());
    }
    for (const auto* atom : orderedAtoms) {
        std::set<std::string> atomVariables;
        visit(*atom, [&](const ast::Variable& var) { atomVariables.insert(var.getName()); });
        std::vector<std::string> passedVariables;
        std::set_intersection(atomVariables.begin(), atomVariables.end(), boundVariables.begin(),
                boundVariables.end(), std::back_inserter(passedVariables));
        plan.steps.push_back(
                {atom, predecessors, std::set<std::string>(passedVariables.begin(), passedVariables.end())});
        predecessors.push_back(atom);
        boundVariables.insert(atomVariables.begin(), atomVariables.end());
    }
    return plan;
}

UnorderedQualifiedNameSet MagicSetTransformer::getTriviallyIgnoredRelations(const TranslationUnit& tu) {
    const auto& program = tu.getProgram();
    const auto& ioTypes = tu.getAnalysis<analysis::IOTypeAnalysis>();
    UnorderedQualifiedNameSet triviallyIgnoredRelations;

    // - Any relations known in constant time (IDB relations)
    for (auto* rel : program.getRelations()) {
        // Input relations
        if (ioTypes.isInput(rel)) {
            triviallyIgnoredRelations.insert(rel->getQualifiedName());
            continue;
        }

        // Any relations not dependent on any atoms
        bool hasRules = false;
        for (auto&& clause : program.getClauses(*rel)) {
            visit(clause->getBodyLiterals(), [&](const Atom& /* atom */) { hasRules = true; });
        }
        if (!hasRules) {
            triviallyIgnoredRelations.insert(rel->getQualifiedName());
        }
    }

    return triviallyIgnoredRelations;
}

UnorderedQualifiedNameSet MagicSetTransformer::getWeaklyIgnoredRelations(const TranslationUnit& tu) {
    const auto& program = tu.getProgram();
    const auto& precedenceGraph = tu.getAnalysis<analysis::PrecedenceGraphAnalysis>().graph();
    const auto& polyAnalysis = tu.getAnalysis<analysis::PolymorphicObjectsAnalysis>();
    UnorderedQualifiedNameSet weaklyIgnoredRelations;

    // Add magic-transform-exclude relations to the weakly ignored set
    for (const auto& relStr : splitString(tu.global().config().get("magic-transform-exclude"), ',')) {
        weaklyIgnoredRelations.insert(QualifiedName::fromString(relStr));
    }

    // Pick up specified relations from config
    UnorderedQualifiedNameSet specifiedRelations;
    for (const auto& relStr : splitString(tu.global().config().get("magic-transform"), ',')) {
        specifiedRelations.insert(QualifiedName::fromString(relStr));
    }

    // Pick up specified relations and ignored relations from relation tags
    for (const auto* rel : program.getRelations()) {
        if (rel->hasQualifier(RelationQualifier::MAGIC)) {
            specifiedRelations.insert(rel->getQualifiedName());
        } else if (rel->hasQualifier(RelationQualifier::NO_MAGIC)) {
            weaklyIgnoredRelations.insert(rel->getQualifiedName());
        }
    }

    // Get the complement if not everything is magic'd
    UnorderedQualifiedNameSet includedRelations;
    std::copy_if(specifiedRelations.begin(), specifiedRelations.end(),
            std::inserter(includedRelations, includedRelations.end()),
            [&](const QualifiedName& qn) { return weaklyIgnoredRelations.count(qn) == 0; });
    if (!contains(includedRelations, QualifiedName::fromString("*"))) {
        for (const Relation* rel : program.getRelations()) {
            if (!contains(specifiedRelations, rel->getQualifiedName())) {
                weaklyIgnoredRelations.insert(rel->getQualifiedName());
            }
        }
    }

    // - Add trivially computable relations
    for (const auto& relName : getTriviallyIgnoredRelations(tu)) {
        weaklyIgnoredRelations.insert(relName);
    }

    // - Any relation with a neglabel
    visit(program, [&](const Atom& atom) {
        const auto& qualifiers = atom.getQualifiedName().getQualifiers();
        if (!qualifiers.empty() && qualifiers[0] == "@neglabel") {
            weaklyIgnoredRelations.insert(atom.getQualifiedName());
        }
    });

    // - Any relation with a clause containing float-related binary constraints
    const std::set<BinaryConstraintOp> floatOps(
            {BinaryConstraintOp::FEQ, BinaryConstraintOp::FNE, BinaryConstraintOp::FLE,
                    BinaryConstraintOp::FGE, BinaryConstraintOp::FLT, BinaryConstraintOp::FGT});
    for (const auto* clause : program.getClauses()) {
        visit(*clause, [&](const BinaryConstraint& bc) {
            if (contains(floatOps, polyAnalysis.getOverloadedOperator(bc))) {
                weaklyIgnoredRelations.insert(clause->getHead()->getQualifiedName());
            }
        });
    }

    // - Any relation with a clause containing order-dependent functors
    const std::set<FunctorOp> orderDepFuncOps(
            {FunctorOp::MOD, FunctorOp::FDIV, FunctorOp::DIV, FunctorOp::UMOD});
    for (const auto* clause : program.getClauses()) {
        visit(*clause, [&](const IntrinsicFunctor& functor) {
            if (contains(orderDepFuncOps, polyAnalysis.getOverloadedFunctionOp(functor))) {
                weaklyIgnoredRelations.insert(clause->getHead()->getQualifiedName());
            }
        });
    }

    // - Any relation with functional dependencies
    for (auto* rel : program.getRelations()) {
        if (!rel->getFunctionalDependencies().empty()) {
            weaklyIgnoredRelations.insert(rel->getQualifiedName());
        }
    }

    // - Any relation with execution plans
    for (auto* clause : program.getClauses()) {
        if (clause->getExecutionPlan() != nullptr) {
            weaklyIgnoredRelations.insert(clause->getHead()->getQualifiedName());
        }
    }

    // - Any atom appearing in a clause containing a counter
    for (auto* clause : program.getClauses()) {
        bool containsCounter = false;
        visit(*clause, [&](const Counter& /* counter */) { containsCounter = true; });
        if (containsCounter) {
            visit(*clause, [&](const Atom& atom) { weaklyIgnoredRelations.insert(atom.getQualifiedName()); });
        }
    }

    // - Deal with strongly ignored relations
    const auto& stronglyIgnoredRelations = getStronglyIgnoredRelations(tu);

    // Add them in directly
    for (const auto& relName : stronglyIgnoredRelations) {
        weaklyIgnoredRelations.insert(relName);
    }

    // Add in any atoms whose magic rules might cause a need for neglabelling
    //  - Essentially, suppose R is strongly-ignored and A depends on R. Then, we must weakly ignore
    //    any relation that appears after A in any clause, otherwise a magic-set might be created that
    //    requires R to be neglabelled.
    for (const auto& relName : stronglyIgnoredRelations) {
        precedenceGraph.visit(program.getRelation(relName), [&](const auto* dependentRel) {
            const auto& depName = dependentRel->getQualifiedName();
            for (const auto* clause : program.getClauses()) {
                const auto& atoms = getBodyLiterals<Atom>(*clause);
                bool startIgnoring = false;
                for (const auto& atom : atoms) {
                    startIgnoring |= (atom->getQualifiedName() == depName);
                    if (startIgnoring) {
                        weaklyIgnoredRelations.insert(atom->getQualifiedName());
                    }
                }
            }
        });
    }

    return weaklyIgnoredRelations;
}

UnorderedQualifiedNameSet MagicSetTransformer::getStronglyIgnoredRelations(const TranslationUnit& tu) {
    const auto& program = tu.getProgram();
    const auto& precedenceGraph = tu.getAnalysis<analysis::PrecedenceGraphAnalysis>().graph();
    UnorderedQualifiedNameSet stronglyIgnoredRelations;

    for (const auto* clause : program.getClauses()) {
        // - Any atom appearing at the head of a clause containing a counter
        if (visitExists(*clause, [](const Counter&) { return true; })) {
            stronglyIgnoredRelations.insert(clause->getHead()->getQualifiedName());
        }

        // relation with a subsuptive clause
        if (isA<SubsumptiveClause>(clause)) {
            stronglyIgnoredRelations.insert(clause->getHead()->getQualifiedName());
        }
    }

    bool fixpointReached = false;
    while (!fixpointReached) {
        fixpointReached = true;
        // - To prevent poslabelling issues, all dependent strata should also be strongly ignored
        UnorderedQualifiedNameSet dependentRelations;
        for (const auto& relName : stronglyIgnoredRelations) {
            precedenceGraph.visit(program.getRelation(relName), [&](const auto* dependentRel) {
                dependentRelations.insert(dependentRel->getQualifiedName());
            });
        }
        for (const auto& depRel : dependentRelations) {
            if (!contains(stronglyIgnoredRelations, depRel)) {
                fixpointReached = false;
                stronglyIgnoredRelations.insert(depRel);
            }
        }

        // - Since we can't duplicate the rules, nothing should be labelled in the bodies as well
        UnorderedQualifiedNameSet bodyRelations;
        for (const auto& relName : stronglyIgnoredRelations) {
            visit(program.getClauses(relName),
                    [&](Atom& atom) { bodyRelations.insert(atom.getQualifiedName()); });
        }
        for (const auto& bodyRel : bodyRelations) {
            if (!contains(stronglyIgnoredRelations, bodyRel)) {
                fixpointReached = false;
                stronglyIgnoredRelations.insert(bodyRel);
            }
        }
    }

    return stronglyIgnoredRelations;
}

UnorderedQualifiedNameSet MagicSetTransformer::getRelationsToNotLabel(const TranslationUnit& tu) {
    UnorderedQualifiedNameSet result;
    for (const auto& name : getTriviallyIgnoredRelations(tu)) {
        result.insert(name);
    }
    for (const auto& name : getStronglyIgnoredRelations(tu)) {
        result.insert(name);
    }
    return result;
}

bool MagicSetTransformer::shouldRun(const TranslationUnit& tu) {
    const Program& program = tu.getProgram();
    if (tu.global().config().has("magic-transform")) return true;
    for (const auto* rel : program.getRelations()) {
        if (rel->hasQualifier(RelationQualifier::MAGIC)) return true;
    }
    return false;
}

bool MagicSetTransformer::transform(TranslationUnit& translationUnit) {
    if (!shouldRun(translationUnit)) return false;

    const auto& program = translationUnit.getProgram();
    const auto profileCardinalities = getProfileCardinalities(translationUnit);
    if (costFallbackDisabled(program)) {
        return PipelineTransformer::transform(translationUnit);
    }

    OrderedQualifiedNameSet sourceRelations;
    for (const auto* relation : program.getRelations()) {
        sourceRelations.insert(relation->getQualifiedName());
    }
    auto sourceProgram = clone(program);
    const auto sourceCost =
            MagicSetProgramCostModel(*sourceProgram, sourceRelations, profileCardinalities).estimate();
    if (!sourceCost.has_value()) {
        if (hasAnnotatedCostStatistics(program) || !profileCardinalities.empty() ||
                !hasInputRelations(translationUnit)) {
            return false;
        }
        return PipelineTransformer::transform(translationUnit);
    }
    const bool changed = PipelineTransformer::transform(translationUnit);
    if (!changed) return changed;

    const auto magicCost =
            MagicSetProgramCostModel(translationUnit.getProgram(), sourceRelations, profileCardinalities)
                    .estimate();
    if (!magicCost.has_value() || magicCost->work > sourceCost->work ||
            magicCost->materializedCardinality > sourceCost->materializedCardinality) {
        translationUnit.setProgram(std::move(sourceProgram));
        return false;
    }
    return true;
}

bool NormaliseDatabaseTransformer::transform(TranslationUnit& translationUnit) {
    bool changed = false;

    /** (1) Partition input and output relations */
    changed |= partitionIO(translationUnit);
    if (changed) translationUnit.invalidateAnalyses();

    /** (2) Separate the IDB from the EDB */
    changed |= extractIDB(translationUnit);
    if (changed) translationUnit.invalidateAnalyses();

    /** (3) Normalise arguments within each clause */
    changed |= normaliseArguments(translationUnit);
    if (changed) translationUnit.invalidateAnalyses();

    /** (4) Querify output relations */
    changed |= querifyOutputRelations(translationUnit);
    if (changed) translationUnit.invalidateAnalyses();

    return changed;
}

bool NormaliseDatabaseTransformer::partitionIO(TranslationUnit& translationUnit) {
    Program& program = translationUnit.getProgram();
    const auto& ioTypes = translationUnit.getAnalysis<analysis::IOTypeAnalysis>();

    // Get all relations that are both input and output
    UnorderedQualifiedNameSet relationsToSplit;
    for (auto* rel : program.getRelations()) {
        if (ioTypes.isInput(rel) && (ioTypes.isOutput(rel) || ioTypes.isPrintSize(rel))) {
            relationsToSplit.insert(rel->getQualifiedName());
        }
    }

    // For each of these relations I, add a new relation I' that's input instead.
    // The old relation I is no longer input, but copies over the data from I'.
    for (auto relName : relationsToSplit) {
        const auto* rel = program.getRelation(relName);
        assert(rel != nullptr && "relation does not exist");
        auto newRelName = QualifiedName(relName);
        newRelName.prepend("@split_in");

        // Create a new intermediate input relation, I'
        auto newRelation = mk<Relation>(newRelName);
        for (const auto* attr : rel->getAttributes()) {
            newRelation->addAttribute(clone(attr));
        }

        // Add the rule I <- I'
        auto newClause = mk<Clause>(relName);
        auto newHeadAtom = newClause->getHead();
        auto newBodyAtom = mk<Atom>(newRelName);
        for (std::size_t i = 0; i < rel->getArity(); i++) {
            std::stringstream varName;
            varName << "@var" << i;
            newHeadAtom->addArgument(mk<ast::Variable>(varName.str()));
            newBodyAtom->addArgument(mk<ast::Variable>(varName.str()));
        }
        newClause->addToBody(std::move(newBodyAtom));

        // New relation I' should be input, original should not
        VecOwn<Directive> iosToAdd;

        // New relation acquires the old relation's input directives
        // (leave any non-input directives as is)
        auto& info = program.getRelationInfo().at(relName);
        info.directives = filter(std::move(info.directives), [&](auto& io) {
            // only interested in acquiring the old relation's input directives
            if (io->getType() == ast::DirectiveType::input) {
                io->setQualifiedName(newRelName);
                iosToAdd.push_back(std::move(io));
                return false;
            }

            return true;
        });

        for (auto& io : iosToAdd) {
            program.addDirective(std::move(io));
        }

        // Add in the new relation and the copy clause
        program.addRelation(std::move(newRelation));
        program.addClause(std::move(newClause));
    }

    return !relationsToSplit.empty();
}

bool NormaliseDatabaseTransformer::extractIDB(TranslationUnit& translationUnit) {
    Program& program = translationUnit.getProgram();
    const auto& ioTypes = translationUnit.getAnalysis<analysis::IOTypeAnalysis>();

    // Helper method to check if an input relation has no associated rules
    auto isStrictlyEDB = [&](const Relation* rel) {
        bool hasRules = false;
        for (auto&& clause : program.getClauses(*rel)) {
            visit(clause->getBodyLiterals(), [&](const Atom& /* atom */) { hasRules = true; });
        }
        return !hasRules;
    };

    // Get all input relations that also have IDB rules attached
    UnorderedQualifiedNameSet inputRelationNames;
    for (auto* rel : program.getRelations()) {
        if (ioTypes.isInput(rel) && !isStrictlyEDB(rel)) {
            assert(!ioTypes.isOutput(rel) && !ioTypes.isPrintSize(rel) &&
                    "input relations should not be output at this stage");
            inputRelationNames.insert(rel->getQualifiedName());
        }
    }

    // Add a new intermediate non-input relation for each
    // These will cover relation appearances in IDB rules
    UnorderedQualifiedNameMap<QualifiedName> inputToIntermediate;
    for (const auto& inputRelationName : inputRelationNames) {
        // Give it a unique name
        QualifiedName intermediateName(inputRelationName);
        intermediateName.prepend("@interm_in");
        inputToIntermediate[inputRelationName] = intermediateName;

        // Add the relation
        auto intermediateRelation = clone(program.getRelation(inputRelationName));
        intermediateRelation->setQualifiedName(intermediateName);
        program.addRelation(std::move(intermediateRelation));
    }

    // Rename them systematically
    renameAtoms(program, inputToIntermediate);

    // Add the rule I' <- I
    for (const auto& inputRelationName : inputRelationNames) {
        auto queryHead = mk<Atom>(inputToIntermediate.at(inputRelationName));
        auto queryLiteral = mk<Atom>(inputRelationName);

        // Give them identical arguments
        const auto* inputRelation = program.getRelation(inputRelationName);
        for (std::size_t i = 0; i < inputRelation->getArity(); i++) {
            std::stringstream var;
            var << "@query_x" << i;
            queryHead->addArgument(mk<ast::Variable>(var.str()));
            queryLiteral->addArgument(mk<ast::Variable>(var.str()));
        }

        auto query = mk<Clause>(std::move(queryHead));
        query->addToBody(std::move(queryLiteral));
        program.addClause(std::move(query));
    }

    return !inputRelationNames.empty();
}

bool NormaliseDatabaseTransformer::querifyOutputRelations(TranslationUnit& translationUnit) {
    Program& program = translationUnit.getProgram();

    // Helper method to check if a relation is a single-rule output query
    auto isStrictlyOutput = [&](const Relation* rel) {
        bool strictlyOutput = true;
        std::size_t ruleCount = 0;

        for (const auto* clause : program.getClauses()) {
            // Check if the relation is used in the body of any rules
            visit(clause->getBodyLiterals(), [&](const Atom& atom) {
                if (atom.getQualifiedName() == rel->getQualifiedName()) {
                    strictlyOutput = false;
                }
            });

            // Keep track of number of rules defining the relation
            if (clause->getHead()->getQualifiedName() == rel->getQualifiedName()) {
                ruleCount++;
            }
        }

        return strictlyOutput && ruleCount <= 1;
    };

    // Get all output relations that need to be normalised
    const auto& ioTypes = translationUnit.getAnalysis<analysis::IOTypeAnalysis>();
    UnorderedQualifiedNameSet outputRelationNames;
    for (auto* rel : program.getRelations()) {
        if ((ioTypes.isOutput(rel) || ioTypes.isPrintSize(rel)) && !isStrictlyOutput(rel)) {
            assert(!ioTypes.isInput(rel) && "output relations should not be input at this stage");
            outputRelationNames.insert(rel->getQualifiedName());
        }
    }

    // Add a new intermediate non-output relation for each
    // These will cover relation appearances in intermediate rules
    UnorderedQualifiedNameMap<QualifiedName> outputToIntermediate;
    for (const auto& outputRelationName : outputRelationNames) {
        // Give it a unique name
        QualifiedName intermediateName(outputRelationName);
        intermediateName.prepend("@interm_out");
        outputToIntermediate[outputRelationName] = intermediateName;

        // Add the relation
        auto intermediateRelation = clone(program.getRelation(outputRelationName));
        intermediateRelation->setQualifiedName(intermediateName);
        program.addRelation(std::move(intermediateRelation));
    }

    // Rename them systematically
    renameAtoms(program, outputToIntermediate);

    // Add the rule I <- I'
    for (const auto& outputRelationName : outputRelationNames) {
        auto queryHead = mk<Atom>(outputRelationName);
        auto queryLiteral = mk<Atom>(outputToIntermediate.at(outputRelationName));

        // Give them identical arguments
        const auto* outputRelation = program.getRelation(outputRelationName);
        for (std::size_t i = 0; i < outputRelation->getArity(); i++) {
            std::stringstream var;
            var << "@query_x" << i;
            queryHead->addArgument(mk<ast::Variable>(var.str()));
            queryLiteral->addArgument(mk<ast::Variable>(var.str()));
        }
        auto query = mk<Clause>(std::move(queryHead));
        query->addToBody(std::move(queryLiteral));
        program.addClause(std::move(query));
    }

    return !outputRelationNames.empty();
}

bool NormaliseDatabaseTransformer::normaliseArguments(TranslationUnit& translationUnit) {
    using Constaints = VecOwn<BinaryConstraint>;

    Program& program = translationUnit.getProgram();

    // Replace all non-variable-arguments nested inside the node with named variables
    // Also, keeps track of constraints to add to keep the clause semantically equivalent
    struct argument_normaliser : public NodeMapper {
        Constaints& constraints;
        int& changeCount;

        argument_normaliser(Constaints& constraints, int& changeCount)
                : constraints(constraints), changeCount(changeCount) {}

        Own<Node> operator()(Own<Node> node) const override {
            if (auto* aggr = as<Aggregator>(node)) {
                // Aggregator variable scopes should be maintained, so changes shouldn't propagate
                // above this level.
                Constaints subConstraints;
                argument_normaliser aggrUpdate(subConstraints, changeCount);
                aggr->apply(aggrUpdate);

                // Add the constraints to this level
                VecOwn<Literal> newBodyLiterals;
                append(newBodyLiterals, cloneRange(aggr->getBodyLiterals()));
                append(newBodyLiterals, cloneRange(subConstraints));

                // Update the node to reflect normalised aggregator
                node = [&]() -> Own<Aggregator> {
                    if (auto* intrinsicAggr = as<IntrinsicAggregator>(aggr)) {
                        return mk<IntrinsicAggregator>(intrinsicAggr->getBaseOperator(),
                                (aggr->getTargetExpression() != nullptr ? clone(aggr->getTargetExpression())
                                                                        : nullptr),
                                std::move(newBodyLiterals));
                    } else {
                        auto* uda = as<UserDefinedAggregator>(aggr);
                        return mk<UserDefinedAggregator>(uda->getBaseOperatorName(), clone(uda->getInit()),
                                (aggr->getTargetExpression() != nullptr ? clone(aggr->getTargetExpression())
                                                                        : nullptr),
                                std::move(newBodyLiterals));
                    }
                }();
            } else {
                // Otherwise, just normalise children as usual.
                node->apply(*this);
            }

            // All non-variables should be normalised
            if (auto* arg = as<Argument>(node)) {
                if (!isA<ast::Variable>(arg)) {
                    std::stringstream name;
                    name << "@abdul" << changeCount++;

                    // Unnamed variables don't need a new constraint, just give them a name
                    if (isA<UnnamedVariable>(arg)) {
                        return mk<ast::Variable>(name.str());
                    }

                    // Link other variables back to their original value with a `<var> = <arg>` constraint
                    constraints.push_back(mk<BinaryConstraint>(
                            BinaryConstraintOp::EQ, mk<ast::Variable>(name.str()), clone(arg)));
                    return mk<ast::Variable>(name.str());
                }
            }
            return node;
        }
    };

    // Transform each clause so that all arguments are:
    //      1) a variable, or
    //      2) the RHS of a `<var> = <arg>` constraint
    bool changed = false;
    for (auto* clause : program.getClauses()) {
        int changeCount = 0;
        Constaints constraintsToAdd;
        argument_normaliser update(constraintsToAdd, changeCount);

        // Apply to each clause head
        clause->getHead()->apply(update);

        // Apply to each body literal that isn't already a `<var> = <arg>` constraint
        for (Literal* lit : clause->getBodyLiterals()) {
            if (auto* bc = as<BinaryConstraint>(lit)) {
                if (isEqConstraint(bc->getBaseOperator()) && isA<ast::Variable>(bc->getLHS())) {
                    continue;
                }
            }
            lit->apply(update);
        }

        // Also apply to each record
        visit(*clause, [&](const RecordInit& rec) {
            for (Argument* arg : rec.getArguments()) {
                arg->apply(update);
            }
        });

        clause->addToBody(clone<Literal>(constraintsToAdd));
        changed |= changeCount != 0;
    }

    return changed;
}

QualifiedName AdornDatabaseTransformer::getAdornmentID(
        const QualifiedName& relName, const std::string& adornmentMarker) {
    if (adornmentMarker == "") return relName;
    QualifiedName adornmentID(relName);
    std::stringstream adornmentMarkerRepr;
    adornmentMarkerRepr << "{" << adornmentMarker << "}";
    adornmentID.append(adornmentMarkerRepr.str());
    return adornmentID;
}

std::string AdornDatabaseTransformer::projectBoundVariables(
        const Program& program, const QualifiedName& relName, const std::string& adornmentMarker) {
    auto projectedAdornment = adornmentMarker;
    if (projectedAdornment.empty()) return projectedAdornment;

    const auto clauses = program.getClauses(relName);
    if (clauses.empty()) return projectedAdornment;

    auto argumentsAreEqual = [](const Clause* clause, std::size_t lhsIndex, std::size_t rhsIndex) {
        const auto& headArgs = clause->getHead()->getArguments();
        const auto* lhs = as<ast::Variable>(headArgs.at(lhsIndex));
        const auto* rhs = as<ast::Variable>(headArgs.at(rhsIndex));
        if (lhs == nullptr || rhs == nullptr) return false;

        std::set<std::string> equivalentVariables({lhs->getName()});
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto* lit : clause->getBodyLiterals()) {
                const auto* constraint = as<BinaryConstraint>(lit);
                if (constraint == nullptr || !isEqConstraint(constraint->getBaseOperator())) continue;

                const auto* constraintLhs = as<ast::Variable>(constraint->getLHS());
                const auto* constraintRhs = as<ast::Variable>(constraint->getRHS());
                if (constraintLhs == nullptr || constraintRhs == nullptr) continue;

                if (contains(equivalentVariables, constraintLhs->getName())) {
                    changed |= equivalentVariables.insert(constraintRhs->getName()).second;
                }
                if (contains(equivalentVariables, constraintRhs->getName())) {
                    changed |= equivalentVariables.insert(constraintLhs->getName()).second;
                }
            }
        }
        return contains(equivalentVariables, rhs->getName());
    };

    for (std::size_t i = 0; i < projectedAdornment.length(); i++) {
        if (projectedAdornment[i] != 'b') continue;
        for (std::size_t j = i + 1; j < projectedAdornment.length(); j++) {
            if (projectedAdornment[j] != 'b') continue;
            const bool alwaysEqual = std::all_of(clauses.begin(), clauses.end(),
                    [&](const Clause* clause) { return argumentsAreEqual(clause, i, j); });
            if (alwaysEqual) {
                projectedAdornment[j] = 'f';
            }
        }
    }

    const MagicSetSipsCostModel costModel(program);
    const auto relationNames = getRelationNames(program);
    const MagicSetProgramCostModel graphCostModel(program, relationNames, {});
    auto estimateAdornment = [&](const std::string& marker) {
        auto estimate = costModel.estimateAdornment(relName, marker.length(), marker);
        const auto graphEstimate =
                graphCostModel.estimateAdornmentWithGraph(relName, marker.length(), marker);
        if (graphEstimate.has_value()) {
            estimate = std::min(estimate.value_or(*graphEstimate), *graphEstimate);
        }
        return estimate;
    };
    auto hasBindingSensitiveEstimate = [&](const std::string& marker) {
        if (costModel.hasBindingSensitiveAdornmentEstimate(relName, marker.length(), marker)) return true;
        const auto estimate = graphCostModel.estimateAdornmentWithGraph(relName, marker.length(), marker);
        if (!estimate.has_value()) return false;
        const std::string freeMarker(marker.length(), 'f');
        const auto freeEstimate =
                graphCostModel.estimateAdornmentWithGraph(relName, freeMarker.length(), freeMarker);
        return freeEstimate.has_value() && (*freeEstimate <= 1 || *estimate < *freeEstimate);
    };

    bool changed = true;
    while (changed) {
        changed = false;
        const auto currentEstimate = estimateAdornment(projectedAdornment);
        if (!currentEstimate.has_value()) break;

        for (std::size_t i = 0; i < projectedAdornment.length(); i++) {
            if (projectedAdornment[i] != 'b') continue;

            auto candidateAdornment = projectedAdornment;
            candidateAdornment[i] = 'f';
            const auto candidateEstimate = estimateAdornment(candidateAdornment);
            const bool bindingSensitive = hasBindingSensitiveEstimate(projectedAdornment) ||
                                          hasBindingSensitiveEstimate(candidateAdornment);
            if (bindingSensitive && candidateEstimate.has_value() && *candidateEstimate <= *currentEstimate) {
                projectedAdornment = std::move(candidateAdornment);
                changed = true;
                break;
            }
        }
    }
    return projectedAdornment;
}

Own<Clause> AdornDatabaseTransformer::adornClause(
        const Program& program, const Clause* clause, const std::string& adornmentMarker) {
    const auto& relName = clause->getHead()->getQualifiedName();
    const auto& headArgs = clause->getHead()->getArguments();
    BindingStore variableBindings(clause);

    /* Note that variables can be bound through:
     *  (1) an appearance in a body atom (strong)
     *  (2) an appearance in a bound field of the head atom (weak)
     *  (3) equality with a fully bound functor (via dependency analysis)
     *
     * When computing (3), appearances (1) and (2) must be separated to maintain the termination semantics of
     * the original program. Functor variables are not considered bound if they are only bound via the head.
     *
     * Justification: Suppose a new variable Y is marked as bound because of its appearance in a functor
     * Y=X+1, and X was already found to be bound:
     *  (1) If X was bound through a body atom, then the behaviour of typical magic-set is exhibited, where
     * the magic-set of Y is bounded by the values that X can take, which is bounded by induction.
     *  (2) If X was bound only through the head atom, then Y is only fixed to an appearance in a magic-atom.
     * In the presence of recursion, this can potentially lead to an infinitely-sized magic-set for an atom.
     *
     * Therefore, bound head atom vars should be marked as weakly bound.
     */
    for (std::size_t i = 0; i < adornmentMarker.length(); i++) {
        const auto* var = as<ast::Variable>(headArgs[i]);
        assert(var != nullptr && "expected only variables in head");
        if (adornmentMarker[i] == 'b') {
            variableBindings.bindVariableWeakly(var->getName());
        }
    }

    // Create the adorned clause with an empty body
    Own<Clause> adornedClause;
    const bool isSubsumption = isA<SubsumptiveClause>(clause);
    if (isSubsumption) {
        adornedClause = mk<SubsumptiveClause>(getAdornmentID(relName, adornmentMarker));
    } else {
        adornedClause = mk<Clause>(getAdornmentID(relName, adornmentMarker));
    }

    // Copy over plans if needed
    if (clause->getExecutionPlan() != nullptr) {
        assert(contains(weaklyIgnoredRelations, clause->getHead()->getQualifiedName()) &&
                "clauses with plans should be ignored");
        adornedClause->setExecutionPlan(clone(clause->getExecutionPlan()));
    }

    // Create the head atom
    auto adornedHeadAtom = adornedClause->getHead();
    assert((adornmentMarker == "" || headArgs.size() == adornmentMarker.length()) &&
            "adornment marker should correspond to head atom variables");
    for (const auto* arg : headArgs) {
        const auto* var = as<ast::Variable>(arg);
        assert(var != nullptr && "expected only variables in head");
        adornedHeadAtom->addArgument(clone(var));
    }

    // Add in adorned body literals
    VecOwn<Literal> adornedBodyLiterals;
    const auto sipsPlan = MagicSetSipsPlan::createCostAware(program, *clause, adornmentMarker);
    for (const auto* lit : sipsPlan.getOrderedLiterals()) {
        if (const auto* negation = as<Negation>(lit)) {
            // Negated atoms should not be adorned, but their clauses should be anyway
            const auto negatedAtomName = negation->getAtom()->getQualifiedName();
            assert(contains(weaklyIgnoredRelations, negatedAtomName) &&
                    "negated atoms should not be adorned");
            queueAdornment(negatedAtomName, "");
        }

        if (!isA<Atom>(lit)) {
            // Non-atoms are added directly
            adornedBodyLiterals.push_back(clone(lit));
            continue;
        }

        const auto* atom = as<Atom>(lit);
        assert(atom != nullptr && "expected atom");

        // Form the appropriate adornment marker
        std::stringstream atomAdornment;
        if (!contains(weaklyIgnoredRelations, atom->getQualifiedName())) {
            for (const auto* arg : atom->getArguments()) {
                const auto* var = as<ast::Variable>(arg);
                assert(var != nullptr && "expected only variables in atom");
                atomAdornment << (variableBindings.isBound(var->getName()) ? "b" : "f");
            }
        }
        const auto projectedAdornment =
                projectBoundVariables(program, atom->getQualifiedName(), atomAdornment.str());
        auto currAtomAdornmentID = getAdornmentID(atom->getQualifiedName(), projectedAdornment);

        // Add to the ToDo queue if needed
        queueAdornment(atom->getQualifiedName(), projectedAdornment);

        // Add the adorned version to the clause
        auto adornedBodyAtom = clone(atom);
        adornedBodyAtom->setQualifiedName(currAtomAdornmentID);
        adornedBodyLiterals.push_back(std::move(adornedBodyAtom));

        // All arguments are now bound
        for (const auto* arg : atom->getArguments()) {
            const auto* var = as<ast::Variable>(arg);
            assert(var != nullptr && "expected only variables in atom");
            variableBindings.bindVariableStrongly(var->getName());
        }
    }
    adornedClause->setBodyLiterals(std::move(adornedBodyLiterals));

    return adornedClause;
}

bool AdornDatabaseTransformer::transform(TranslationUnit& translationUnit) {
    Program& program = translationUnit.getProgram();
    const auto& ioTypes = translationUnit.getAnalysis<analysis::IOTypeAnalysis>();
    weaklyIgnoredRelations = getWeaklyIgnoredRelations(translationUnit);

    // Output relations trigger the adornment process
    for (const auto* rel : program.getRelations()) {
        if (ioTypes.isOutput(rel) || ioTypes.isPrintSize(rel)) {
            queueAdornment(rel->getQualifiedName(), "");
        }
    }

    bool changed = false;

    // Keep going while there's things to adorn
    while (hasAdornmentToProcess()) {
        // Pop off the next head adornment to do
        const auto& [relName, adornmentMarker] = nextAdornmentToProcess();

        // Add the adorned relation if needed
        if (adornmentMarker != "") {
            const auto* rel = program.getRelation(relName);
            assert(rel != nullptr && "relation does not exist");

            // TODO: How does this interact with fundeps? Should they be copied over as well?
            auto adornedRelation = mk<Relation>(getAdornmentID(relName, adornmentMarker));
            for (const auto* attr : rel->getAttributes()) {
                adornedRelation->addAttribute(clone(attr));
            }
            program.addRelation(std::move(adornedRelation));
        }

        // Adorn every clause correspondingly
        for (auto&& clause : program.getClauses(relName)) {
            changed = true;
            program.addClause(adornClause(program, &*clause, adornmentMarker));

            if (adornmentMarker == "") {
                program.removeClause(*clause);
            }
        }
    }

    return changed;
}

QualifiedName NegativeLabellingTransformer::getNegativeLabel(const QualifiedName& name) {
    QualifiedName newName(name);
    newName.prepend("@neglabel");
    return newName;
}

QualifiedName PositiveLabellingTransformer::getPositiveLabel(const QualifiedName& name, std::size_t count) {
    std::stringstream label;
    label << "@poscopy_" << count;
    QualifiedName labelledName(name);
    labelledName.prepend(label.str());
    return labelledName;
}

bool LabelDatabaseTransformer::isNegativelyLabelled(const QualifiedName& name) {
    auto qualifiers = name.getQualifiers();
    assert(!qualifiers.empty() && "unexpected empty qualifier list");
    return qualifiers[0] == "@neglabel";
}

bool NegativeLabellingTransformer::transform(TranslationUnit& translationUnit) {
    const auto& sccGraph = translationUnit.getAnalysis<analysis::SCCGraphAnalysis>();
    Program& program = translationUnit.getProgram();

    UnorderedQualifiedNameSet relationsToLabel;
    VecOwn<Clause> clausesToAdd;
    const auto& relationsToNotLabel = getRelationsToNotLabel(translationUnit);

    // Negatively label all relations that might affect stratification after MST
    //      - Negated relations
    //      - Relations that appear in aggregators
    visit(program, [&](const Negation& neg) {
        auto* atom = neg.getAtom();
        auto relName = atom->getQualifiedName();
        if (contains(relationsToNotLabel, relName)) return;
        atom->setQualifiedName(getNegativeLabel(relName));
        relationsToLabel.insert(relName);
    });
    visit(program, [&](Aggregator& aggr) {
        visit(aggr, [&](Atom& atom) {
            auto relName = atom.getQualifiedName();
            if (contains(relationsToNotLabel, relName)) return;
            atom.setQualifiedName(getNegativeLabel(relName));
            relationsToLabel.insert(relName);
        });
    });

    // Copy over the rules for labelled relations one stratum at a time
    for (std::size_t stratum = 0; stratum < sccGraph.getNumberOfSCCs(); stratum++) {
        // Check which relations to label in this stratum
        const auto& stratumRels = sccGraph.getInternalRelations(stratum);
        UnorderedQualifiedNameMap<QualifiedName> newSccFriendNames;
        for (const auto* rel : stratumRels) {
            auto relName = rel->getQualifiedName();
            if (contains(relationsToNotLabel, relName)) continue;
            relationsToLabel.insert(relName);
            newSccFriendNames[relName] = getNegativeLabel(relName);
        }

        // Negatively label the relations in a new copy of this stratum
        for (const auto* rel : stratumRels) {
            if (contains(relationsToNotLabel, rel->getQualifiedName())) continue;

            for (auto&& clause : program.getClauses(*rel)) {
                auto neggedClause = clone(clause);
                renameAtoms(neggedClause, newSccFriendNames);
                clausesToAdd.push_back(std::move(neggedClause));
            }
        }
    }

    // Add in all the relations that were labelled
    for (const auto& relName : relationsToLabel) {
        const auto* originalRel = program.getRelation(relName);
        assert(originalRel != nullptr && "unlabelled relation does not exist");
        auto labelledRelation = clone(originalRel);
        labelledRelation->setQualifiedName(getNegativeLabel(relName));
        program.addRelation(std::move(labelledRelation));
    }

    // Add in all the negged clauses
    for (auto&& clause : clausesToAdd) {
        program.addClause(std::move(clause));
    }

    return !relationsToLabel.empty();
}

bool PositiveLabellingTransformer::transform(TranslationUnit& translationUnit) {
    Program& program = translationUnit.getProgram();
    const auto& sccGraph = translationUnit.getAnalysis<analysis::SCCGraphAnalysis>();
    const auto& precedenceGraph = translationUnit.getAnalysis<analysis::PrecedenceGraphAnalysis>().graph();
    const auto& relationsToNotLabel = getRelationsToNotLabel(translationUnit);

    // Partition the strata into neglabelled and regular
    std::set<std::size_t> neglabelledStrata;
    std::map<std::size_t, std::size_t> originalStrataCopyCount;
    for (std::size_t stratum = 0; stratum < sccGraph.getNumberOfSCCs(); stratum++) {
        std::size_t numNeggedRelations = 0;
        const auto& stratumRels = sccGraph.getInternalRelations(stratum);

        // Count how many relations in this node are neglabelled
        for (const auto* rel : stratumRels) {
            if (isNegativelyLabelled(rel->getQualifiedName())) {
                numNeggedRelations++;
            }
        }
        assert((numNeggedRelations == 0 || numNeggedRelations == stratumRels.size()) &&
                "stratum cannot contain a mix of neglabelled and unlabelled relations");

        if (numNeggedRelations > 0) {
            // This is a neglabelled stratum that will not be copied
            neglabelledStrata.insert(stratum);
        } else {
            // This is a regular stratum that may be copied
            originalStrataCopyCount[stratum] = 0;
        }
    }

    // Keep track of strata that depend on each stratum
    // e.g. T in dependentStrata[S] iff a relation in T depends on a relation in S
    std::map<std::size_t, std::set<std::size_t>> dependentStrata;
    for (std::size_t stratum = 0; stratum < sccGraph.getNumberOfSCCs(); stratum++) {
        dependentStrata[stratum] = std::set<std::size_t>();
    }
    for (const auto* rel : program.getRelations()) {
        std::size_t stratum = sccGraph.getSCC(rel);
        precedenceGraph.visit(rel, [&](const auto* dependentRel) {
            dependentStrata[stratum].insert(sccGraph.getSCC(dependentRel));
        });
    }

    // Label the positive derived literals in the clauses of neglabelled relations
    // Need a new copy of those relations up to that point for each
    for (std::size_t stratum = 0; stratum < sccGraph.getNumberOfSCCs(); stratum++) {
        if (!contains(neglabelledStrata, stratum)) continue;

        // Rename in the current stratum
        for (const auto* rel : sccGraph.getInternalRelations(stratum)) {
            assert(isNegativelyLabelled(rel->getQualifiedName()) &&
                    "should only be looking at neglabelled strata");
            UnorderedQualifiedNameSet relsToCopy;

            // Get the unignored unlabelled relations appearing in the rules
            for (auto&& clause : program.getClauses(*rel)) {
                visit(*clause, [&](const Atom& atom) {
                    const auto& name = atom.getQualifiedName();
                    if (!contains(relationsToNotLabel, name) && !isNegativelyLabelled(name)) {
                        relsToCopy.insert(name);
                    }
                });
            }

            UnorderedQualifiedNameMap<QualifiedName> labelledNames;
            for (const auto& relName : relsToCopy) {
                std::size_t relStratum = sccGraph.getSCC(program.getRelation(relName));
                std::size_t copyCount = originalStrataCopyCount.at(relStratum) + 1;
                labelledNames[relName] = getPositiveLabel(relName, copyCount);
            }

            // Positively label them
            renameAtoms(program, rel->getQualifiedName(), labelledNames);
        }

        // Create the rules (from all previous strata) for the newly positive labelled literals
        for (std::size_t pos = stratum; pos > 0; pos--) {
            const std::size_t preStratum = pos - 1;
            if (contains(neglabelledStrata, preStratum)) continue;
            if (!contains(dependentStrata[preStratum], stratum)) continue;

            for (const auto* rel : sccGraph.getInternalRelations(preStratum)) {
                if (contains(relationsToNotLabel, rel->getQualifiedName())) continue;

                for (auto&& clause : program.getClauses(*rel)) {
                    // Grab the new names for all unignored unlabelled positive atoms
                    UnorderedQualifiedNameMap<QualifiedName> labelledNames;
                    visit(*clause, [&](const Atom& atom) {
                        const auto& relName = atom.getQualifiedName();
                        if (contains(relationsToNotLabel, relName) || isNegativelyLabelled(relName)) return;
                        std::size_t relStratum = sccGraph.getSCC(program.getRelation(relName));
                        std::size_t copyCount = originalStrataCopyCount.at(relStratum) + 1;
                        labelledNames[relName] = getPositiveLabel(relName, copyCount);
                    });

                    // Rename atoms accordingly
                    auto labelledClause = clone(clause);
                    renameAtoms(labelledClause, labelledNames);
                    program.addClause(std::move(labelledClause));
                }
            }

            originalStrataCopyCount[preStratum]++;
        }
    }

    // Add each copy for each relation in
    bool changed = false;
    for (const auto& [stratum, numCopies] : originalStrataCopyCount) {
        const auto& stratumRels = sccGraph.getInternalRelations(stratum);
        for (std::size_t copy = 0; copy < numCopies; copy++) {
            for (auto* rel : stratumRels) {
                auto newRelation = clone(rel);
                newRelation->setQualifiedName(getPositiveLabel(newRelation->getQualifiedName(), copy + 1));
                program.addRelation(std::move(newRelation));
                changed = true;
            }
        }
    }
    return changed;
}

bool MagicSetCoreTransformer::isAdorned(const QualifiedName& name) {
    // Grab the final qualifier - this is where the adornment is if it exists
    auto qualifiers = name.getQualifiers();
    assert(!qualifiers.empty() && "unexpected empty qualifier list");
    auto finalQualifier = qualifiers[qualifiers.size() - 1];
    assert(finalQualifier.length() > 0 && "unexpected empty qualifier");

    // Pattern: {[bf]*}
    if (finalQualifier[0] == '{' && finalQualifier[finalQualifier.length() - 1] == '}') {
        for (std::size_t i = 1; i < finalQualifier.length() - 1; i++) {
            char curBindingType = finalQualifier[i];
            if (curBindingType != 'b' && curBindingType != 'f') {
                return false;
            }
        }
        return true;
    }
    return false;
}

std::string MagicSetCoreTransformer::getAdornment(const QualifiedName& name) {
    assert(isAdorned(name) && "relation not adorned");
    auto qualifiers = name.getQualifiers();
    auto finalQualifier = qualifiers[qualifiers.size() - 1];
    std::stringstream binding;
    for (std::size_t i = 1; i < finalQualifier.length() - 1; i++) {
        binding << finalQualifier[i];
    }
    return binding.str();
}

QualifiedName MagicSetCoreTransformer::getMagicName(const QualifiedName& name) {
    assert(isAdorned(name) && "cannot magify unadorned predicates");
    QualifiedName magicRelName(name);
    magicRelName.prepend("@magic");
    return magicRelName;
}

Own<Atom> MagicSetCoreTransformer::createMagicAtom(const Atom* atom) {
    auto origRelName = atom->getQualifiedName();
    auto args = atom->getArguments();

    auto magicAtom = mk<Atom>(getMagicName(origRelName));

    auto adornmentMarker = getAdornment(origRelName);
    for (std::size_t i = 0; i < args.size(); i++) {
        if (adornmentMarker[i] == 'b') {
            magicAtom->addArgument(clone(args[i]));
        }
    }

    return magicAtom;
}

void MagicSetCoreTransformer::addRelevantVariables(
        std::set<std::string>& variables, const std::vector<const BinaryConstraint*> eqConstraints) {
    // Variables constrained by constants or by chains that eventually reach constants may be introduced into
    // magic rules. Plain variable-variable equalities to right-side atoms do not constrain the demand on
    // their own, so they should not introduce otherwise irrelevant variables.
    std::set<std::string> constrainedVariables;
    auto allVariablesConstrained = [&](const Argument* arg) {
        bool constrained = true;
        visit(*arg, [&](const ast::Variable& var) {
            constrained &= contains(constrainedVariables, var.getName());
        });
        return constrained;
    };

    bool constrainedFixpointReached = false;
    while (!constrainedFixpointReached) {
        constrainedFixpointReached = true;
        for (const auto* eqConstraint : eqConstraints) {
            auto addConstrainedVariable = [&](const Argument* lhs, const Argument* rhs) {
                const auto* lhsVar = as<ast::Variable>(lhs);
                if (lhsVar == nullptr || contains(constrainedVariables, lhsVar->getName())) return true;
                if (!allVariablesConstrained(rhs)) return true;
                constrainedVariables.insert(lhsVar->getName());
                return false;
            };
            constrainedFixpointReached &=
                    addConstrainedVariable(eqConstraint->getLHS(), eqConstraint->getRHS());
            constrainedFixpointReached &=
                    addConstrainedVariable(eqConstraint->getRHS(), eqConstraint->getLHS());
        }
    }

    // Helper method to check if all variables in an argument are bound
    auto isFullyBound = [&](const Argument* arg) {
        bool fullyBound = true;
        visit(*arg, [&](const ast::Variable& var) { fullyBound &= contains(variables, var.getName()); });
        return fullyBound;
    };

    // Helper method to add all newly relevant variables given a lhs = rhs constraint
    auto addLocallyRelevantVariables = [&](const Argument* lhs, const Argument* rhs) {
        const auto* lhsVar = as<ast::Variable>(lhs);
        if (lhsVar == nullptr) return true;

        // if the rhs is fully bound, lhs is now bound
        if (!contains(variables, lhsVar->getName())) {
            if (isFullyBound(rhs)) {
                if (isA<ast::Variable>(rhs) && !contains(constrainedVariables, lhsVar->getName())) {
                    return true;
                }
                variables.insert(lhsVar->getName());
                return false;
            } else {
                return true;
            }
        }

        // if the rhs is a record, and lhs is a bound var, then all rhs vars are bound
        bool fixpointReached = true;
        if (const auto* rhsRec = as<RecordInit>(rhs)) {
            for (const auto* arg : rhsRec->getArguments()) {
                const auto* subVar = as<ast::Variable>(arg);
                assert(subVar != nullptr && "expected only variable arguments");
                if (!contains(variables, subVar->getName())) {
                    fixpointReached = false;
                    variables.insert(subVar->getName());
                }
            }
        }

        return fixpointReached;
    };

    // Keep adding in relevant variables until we reach a fixpoint
    bool fixpointReached = false;
    while (!fixpointReached) {
        fixpointReached = true;
        for (const auto* eqConstraint : eqConstraints) {
            assert(isEqConstraint(eqConstraint->getBaseOperator()) && "expected only eq constraints");
            fixpointReached &= addLocallyRelevantVariables(eqConstraint->getLHS(), eqConstraint->getRHS());
            fixpointReached &= addLocallyRelevantVariables(eqConstraint->getRHS(), eqConstraint->getLHS());
        }
    }
}

std::vector<const Atom*> MagicSetCoreTransformer::selectConstrainingAtoms(const Program& program,
        const Atom* atom, const Clause* clause, const Atom* headMagicAtom,
        const std::vector<const Atom*>& predecessors,
        const std::vector<const BinaryConstraint*> eqConstraints) {
    const MagicSetSipsCostModel costModel(program);
    const auto relationNames = getRelationNames(program);
    const MagicSetProgramCostModel graphCostModel(program, relationNames, {});
    const auto magicAtom = createMagicAtom(atom);
    std::vector<const Atom*> staticallyNecessaryAtoms;

    auto addVariables = [](std::set<std::string>& variables, const auto& node) {
        visit(node, [&](const ast::Variable& var) { variables.insert(var.getName()); });
    };

    for (const auto* candidate : predecessors) {
        const auto candidateArguments = candidate->getArguments();
        const bool onlyVariableArguments = std::all_of(candidateArguments.begin(), candidateArguments.end(),
                [](const Argument* arg) { return isA<ast::Variable>(arg); });
        if (!onlyVariableArguments || !costModel.isKnownNonEmptyFactOnly(candidate->getQualifiedName())) {
            staticallyNecessaryAtoms.push_back(candidate);
            continue;
        }

        std::set<std::string> candidateVariables;
        addVariables(candidateVariables, *candidate);

        std::set<std::string> externallyUsedVariables;
        addVariables(externallyUsedVariables, *magicAtom);
        if (headMagicAtom != nullptr) addVariables(externallyUsedVariables, *headMagicAtom);
        addVariables(externallyUsedVariables, eqConstraints);
        for (const auto* other : predecessors) {
            if (other != candidate) addVariables(externallyUsedVariables, *other);
        }

        std::vector<std::string> sharedVariables;
        std::set_intersection(candidateVariables.begin(), candidateVariables.end(),
                externallyUsedVariables.begin(), externallyUsedVariables.end(),
                std::back_inserter(sharedVariables));
        if (!sharedVariables.empty()) {
            staticallyNecessaryAtoms.push_back(candidate);
        }
    }

    auto isSafeMagicRule = [&](const std::vector<const Atom*>& context) {
        BindingStore variableBindings(clause);
        if (headMagicAtom != nullptr) {
            visit(*headMagicAtom,
                    [&](const ast::Variable& var) { variableBindings.bindVariableWeakly(var.getName()); });
        }
        visit(context,
                [&](const ast::Variable& var) { variableBindings.bindVariableStrongly(var.getName()); });
        bool safe = true;
        for (const auto* arg : magicAtom->getArguments()) {
            safe &= variableBindings.isBound(arg);
        }
        return safe;
    };

    auto estimateTargetInContext = [&](const std::vector<const Atom*>& context) {
        BindingStore variableBindings(clause);
        if (headMagicAtom != nullptr) {
            visit(*headMagicAtom,
                    [&](const ast::Variable& var) { variableBindings.bindVariableWeakly(var.getName()); });
        }
        visit(context,
                [&](const ast::Variable& var) { variableBindings.bindVariableStrongly(var.getName()); });
        auto estimate = costModel.estimate(*atom, variableBindings).cardinality;
        const auto graphEstimate =
                graphCostModel.estimateAccessInContext(*atom, *clause, headMagicAtom, context);
        if (graphEstimate.has_value()) {
            estimate = std::min(estimate.value_or(*graphEstimate), *graphEstimate);
        }
        return estimate;
    };

    // Walk the potential magic set from left to right. Previously selected
    // atoms and the unvisited suffix form the optimistic context described by
    // the SIPS cost model: retain the candidate only if it further narrows the
    // target estimate. Unknown estimates remain conservative.
    std::vector<const Atom*> constrainingAtoms;
    for (std::size_t i = 0; i < staticallyNecessaryAtoms.size(); i++) {
        const auto* candidate = staticallyNecessaryAtoms[i];
        auto contextWithoutCandidate = constrainingAtoms;
        contextWithoutCandidate.insert(contextWithoutCandidate.end(),
                staticallyNecessaryAtoms.begin() + i + 1, staticallyNecessaryAtoms.end());
        if (!isSafeMagicRule(contextWithoutCandidate)) {
            constrainingAtoms.push_back(candidate);
            continue;
        }

        auto contextWithCandidate = contextWithoutCandidate;
        contextWithCandidate.push_back(candidate);
        const auto estimateWithoutCandidate = estimateTargetInContext(contextWithoutCandidate);
        const auto estimateWithCandidate = estimateTargetInContext(contextWithCandidate);
        if (!estimateWithoutCandidate.has_value() || !estimateWithCandidate.has_value() ||
                *estimateWithCandidate < *estimateWithoutCandidate) {
            constrainingAtoms.push_back(candidate);
        }
    }
    return constrainingAtoms;
}

Own<Clause> MagicSetCoreTransformer::createMagicClause(const Atom* atom, const Atom* headMagicAtom,
        const std::vector<const Atom*>& constrainingAtoms,
        const std::vector<const BinaryConstraint*> eqConstraints) {
    auto magicClause = mk<Clause>(createMagicAtom(atom));
    // Add in all constraining atoms
    if (headMagicAtom != nullptr) {
        magicClause->addToBody(clone(headMagicAtom));
    }
    magicClause->addToBody(clone<Literal>(constrainingAtoms));
    auto magicHead = magicClause->getHead();

    // Get the set of all variables that will be relevant to the magic clause
    std::set<std::string> relevantVariables;
    visit(constrainingAtoms, [&](const ast::Variable& var) { relevantVariables.insert(var.getName()); });
    visit(*magicHead, [&](const ast::Variable& var) { relevantVariables.insert(var.getName()); });
    if (headMagicAtom != nullptr) {
        visit(*headMagicAtom, [&](const ast::Variable& var) { relevantVariables.insert(var.getName()); });
    }
    addRelevantVariables(relevantVariables, eqConstraints);

    // Add in all eq constraints containing ONLY relevant variables
    for (const auto* eqConstraint : eqConstraints) {
        bool addConstraint = true;
        visit(*eqConstraint, [&](const ast::Variable& var) {
            if (!contains(relevantVariables, var.getName())) {
                addConstraint = false;
            }
        });

        if (addConstraint) magicClause->addToBody(clone(eqConstraint));
    }

    return magicClause;
}

std::vector<const BinaryConstraint*> MagicSetCoreTransformer::getBindingEqualityConstraints(
        const Clause* clause) {
    std::vector<const BinaryConstraint*> equalityConstraints;
    for (const auto* lit : clause->getBodyLiterals()) {
        const auto* bc = as<BinaryConstraint>(lit);
        if (bc == nullptr || !isEqConstraint(bc->getBaseOperator())) continue;
        if (isA<ast::Variable>(bc->getLHS()) || isA<Constant>(bc->getRHS())) {
            bool containsAggrs = false;
            visit(*bc, [&](const Aggregator& /* aggr */) { containsAggrs = true; });
            if (!containsAggrs) {
                equalityConstraints.push_back(bc);
            }
        }
    }
    return equalityConstraints;
}

bool MagicSetCoreTransformer::transform(TranslationUnit& translationUnit) {
    Program& program = translationUnit.getProgram();

    /** Perform the Magic Set Transformation */
    for (auto* clause : program.getClauses()) {
        auto adorned = isAdorned(ast::getName(*clause));

        // (1) Add the associated magic rules
        auto eqConstraints = getBindingEqualityConstraints(clause);
        Own<Atom> headMagicAtom;
        if (adorned) {
            // Add the specialising head atom
            // Output relations are not specialised, and so the head will not contribute to specialisation
            headMagicAtom = createMagicAtom(clause->getHead());
        }

        const auto headAdornment = adorned ? getAdornment(clause->getHead()->getQualifiedName()) : "";
        const auto sipsPlan = MagicSetSipsPlan::createFromClauseOrder(*clause, headAdornment);
        for (const auto& step : sipsPlan.getSteps()) {
            if (isAdorned(step.atom->getQualifiedName())) {
                const auto constrainingAtoms = selectConstrainingAtoms(
                        program, step.atom, clause, headMagicAtom.get(), step.predecessors, eqConstraints);
                program.addClause(
                        createMagicClause(step.atom, headMagicAtom.get(), constrainingAtoms, eqConstraints));
            }
        }

        // (2) Refined clause by adding magic atom.
        //     Unadorned relations need not be refined, as every possible tuple is relevant.
        if (adorned) {
            // Refine the clause with a prepended magic atom
            auto lits = clone(clause->getBodyLiterals());
            lits.insert(lits.begin(), createMagicAtom(clause->getHead()));
            // modify in place instead of clone/add/remove-old in order to keep AST diffs pretty
            clause->setBodyLiterals(std::move(lits));
        }
    }

    // Add in the magic relations
    bool changed = false;
    for (const auto* rel : program.getRelations()) {
        const auto& origName = rel->getQualifiedName();
        if (!isAdorned(origName)) continue;
        auto magicRelation = mk<Relation>(getMagicName(origName));
        auto attributes = program.getRelation(origName)->getAttributes();
        auto adornmentMarker = getAdornment(origName);
        for (std::size_t i = 0; i < attributes.size(); i++) {
            if (adornmentMarker[i] == 'b') {
                magicRelation->addAttribute(clone(attributes[i]));
            }
        }
        changed = true;
        program.addRelation(std::move(magicRelation));
    }
    return changed;
}

}  // namespace souffle::ast::transform
