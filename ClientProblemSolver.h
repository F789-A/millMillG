#pragma once
#include <vector>

using ivector = std::vector<int>;
using itable = std::vector<ivector>;

std::tuple<int, int, ivector, ivector> SolveClientProblem(const ivector& leaderPrice,
	const ivector& followerPrice,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower);

std::tuple<int, ivector, ivector> SolveClientOneLevelProblem(const ivector& prices,
	const ivector& budgets,
	const itable& transCosts);

std::pair<int, int> SolveClientProblemOptimized(const ivector& leaderPrice,
	const ivector& followerPrice,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower);

int SolveClientOneLevelProblemOptimized(const ivector& prices,
	const ivector& budgets,
	const itable& transCosts);