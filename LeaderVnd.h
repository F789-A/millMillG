#pragma once

#include "FollowerVnd.h"
#include <vector>
#include <chrono>

using ivector = std::vector<int>;
using itable = std::vector<ivector>;

enum class  StackMode
{
	NoStack,
	LimitedStack,
	UnlimitedStack
};

std::tuple<int, std::chrono::milliseconds> LeaderVnd(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const int flipCountL,
	const int flipCountF,
	const VndMode mode,
	const StackMode stackMode,
	const std::chrono::milliseconds timeLimit);

std::tuple<int, std::chrono::milliseconds> LeaderVnd(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const int flipCountL,
	const std::chrono::milliseconds timeLimit);