//===----------------------------------------------------------------------===//
//                         DuckDB
//
// duckdb/optimizer/relation_statistics/relation_statistics_helper.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "duckdb/common/optional.hpp"
#include "duckdb/common/enums/join_type.hpp"
#include "duckdb/common/helper.hpp"
#include "duckdb/optimizer/relation_statistics/relation_statistics.hpp"
#include "duckdb/planner/filter/expression_filter.hpp"
#include "duckdb/planner/logical_operator.hpp"

namespace duckdb {

class ClientContext;
class Expression;
class LogicalAggregate;
class LogicalColumnDataGet;
class LogicalComparisonJoin;
class LogicalDelimGet;
class LogicalDistinct;
class LogicalDummyScan;
class LogicalEmptyResult;
class LogicalExpressionGet;
class LogicalFilter;
class LogicalGet;
class LogicalLimit;
class LogicalProjection;
class LogicalWindow;

struct SemiAntiJoinDomain {
	idx_t total_domain;
	idx_t rhs_current_domain;
	ColumnBinding preserved_binding;
	ColumnBinding rhs_binding;
};

struct SemiAntiJoinCardinalityEstimate {
	double cardinality;
	bool used_domain_evidence;
};

class RelationStatisticsHelper {
public:
	static constexpr double DEFAULT_SELECTIVITY = 0.2;

public:
	static idx_t InspectTableFilter(idx_t cardinality, const TableFilter &filter, BaseStatistics &base_stats);
	static RelationStats ExtractGetStats(LogicalGet &get, ClientContext &context);
	static RelationStats ExtractDelimGetStats(LogicalDelimGet &delim_get, ClientContext &context);
	static RelationStats ExtractDummyScanStats(LogicalDummyScan &dummy_scan, ClientContext &context);
	static RelationStats ExtractExpressionGetStats(LogicalExpressionGet &expression_get, ClientContext &context);
	static RelationStats ExtractColumnDataGetStats(LogicalColumnDataGet &column_data_get, ClientContext &context);
	static RelationStats ExtractExplainStats(LogicalOperator &op);
	static optional<RelationStats> ExtractOperatorStats(LogicalOperator &op, ClientContext &context,
	                                                    const vector<reference<const RelationStats>> &child_stats);
	static optional<RelationStats> ExtractProjectionStats(LogicalProjection &projection,
	                                                      const RelationStats &child_stats);
	static optional<RelationStats> ExtractAggregationStats(LogicalAggregate &aggregate,
	                                                       const RelationStats &child_stats, ClientContext &context);
	static optional<RelationStats> ExtractWindowStats(LogicalWindow &window, const RelationStats &child_stats);
	static optional<RelationStats> ExtractDistinctStats(LogicalDistinct &distinct, const RelationStats &child_stats);
	static optional<RelationStats> ExtractFilterStats(LogicalFilter &filter, const RelationStats &child_stats);
	static optional<RelationStats> ExtractLimitStats(LogicalLimit &limit, const RelationStats &child_stats);
	static RelationStats ExtractEmptyResultStats(LogicalEmptyResult &empty);
	static optional<RelationStats> ProjectOutputStats(const RelationStats &stats, LogicalOperator &op);
	static optional<RelationStats> RebindOutputStats(const RelationStats &stats, LogicalOperator &op);
	static optional<DistinctCount> SelectTotalDomain(const vector<DistinctCount> &domains);
	static idx_t EstimateDistinctCardinality(const vector<DistinctCount> &distinct_counts, idx_t input_cardinality);
	static DistinctCount EstimateCurrentDomain(const DistinctCount &current_domain, idx_t input_cardinality,
	                                           idx_t output_cardinality);
	static void ApplyCardinality(RelationStats &stats, idx_t output_cardinality);
	//! Share fallback policy between ordinary statistics and scaled join cardinalities.
	template <class T>
	static T EstimateSemiAntiJoinFallbackCardinality(const T &preserved_cardinality, idx_t rhs_cardinality,
	                                                 JoinType join_type) {
		auto is_anti = join_type == JoinType::ANTI || join_type == JoinType::RIGHT_ANTI;
		if (rhs_cardinality == 0) {
			return is_anti ? MaxValue(T(0), preserved_cardinality) : T(0);
		}
		// Retain fractional estimates while composing costs.
		auto estimate = MinValue(preserved_cardinality, MaxValue(T(1), preserved_cardinality * T(DEFAULT_SELECTIVITY)));
		return MaxValue(T(0), estimate);
	}
	//! Lowest fraction of the preserved side an ANTI join can keep, from its equality keys' distinct counts. A left
	//! row can only match if its key value appears on the right, so with a uniform key distribution at most
	//! rhs_distinct / lhs_distinct of the left rows match, per key; a composite key matches at most as often as its
	//! most selective column. The left count must be an estimate of the real distinct count (HLL or exact), since
	//! an upper bound there would overstate what survives; any right count works, as each is an upper bound.
	//! Returns 0 when no key qualifies, which leaves the estimate unchanged.
	static double GetAntiJoinKeepFloor(const vector<pair<DistinctCount, DistinctCount>> &preserved_and_rhs_domains);
	//! Raise an ANTI join estimate that used no domain evidence to the key-coverage floor.
	static double ApplyAntiJoinKeepFloor(double estimate, double preserved_cardinality, double keep_floor);
	static SemiAntiJoinCardinalityEstimate EstimateSemiAntiJoinFallback(double preserved_cardinality,
	                                                                    idx_t rhs_cardinality, JoinType join_type);
	static SemiAntiJoinCardinalityEstimate
	EstimateSemiAntiJoinCardinality(double preserved_cardinality, idx_t rhs_cardinality, double rhs_row_retention,
	                                JoinType join_type, const vector<SemiAntiJoinDomain> &domains, bool has_residual);
	static SemiAntiJoinCardinalityEstimate
	EstimateSemiAntiJoinCardinality(LogicalComparisonJoin &join, const RelationStats &left, const RelationStats &right);
	static optional_idx EstimateDirectFilterDomain(const Expression &expression, optional<ColumnBinding> target_binding,
	                                               idx_t maximum_domain);

private:
	static unique_ptr<BaseStatistics> GetColumnStatistics(LogicalGet &get, ClientContext &context,
	                                                      const ColumnIndex &column_id);
};

} // namespace duckdb
