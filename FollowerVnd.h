#pragma once
#include <vector>

using ivector = std::vector<int>;
using itable = std::vector<ivector>;

enum class VndMode
{
	BestImprove,
	FirstImprove
};

std::tuple<int, int, ivector> FollowerVndBestImprove(const ivector& leaderPrices,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& followerPricesUB,
	const ivector& startPrices,
	const int flipCount);

std::tuple<int, int, ivector> FollowerVndFirstImprove(const ivector& leaderPrices,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& followerPricesUB,
	const ivector& startPrices,
	const int flipCount);

std::tuple<int, int, ivector> FollowerVnd(const ivector& leaderPrices,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& followerPricesUB,
	const ivector& startPrices,
	const int flipCount,
	const VndMode mode);