#pragma once
#include <tuple>
#include <vector>
#include <chrono>

using ivector = std::vector<int>;
using itable = std::vector<ivector>;

std::tuple<int, std::chrono::milliseconds> LowerBoundUM(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const std::chrono::milliseconds timeLimit);

std::tuple<int, std::chrono::milliseconds> LowerBoundMD(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const std::chrono::milliseconds timeLimit);

std::tuple<int, std::chrono::milliseconds> UpperBoundHP(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const std::chrono::milliseconds timeLimit);

