#pragma once

#include <vector>
#include <tuple>
#include <optional>

using ivector = std::vector<int>;
using itable = std::vector<ivector>;

namespace GurobiSolver
{
std::tuple<int, ivector> SolveSingleLevelProblem(const ivector& budgets, const itable& transCosts, const ivector& pricesUB, const std::optional<ivector>& startSolution = std::nullopt, std::optional<double> timeLimitSec = std::nullopt);
std::tuple<int, int, ivector> SolveCooperativeProblem(const ivector& leaderPrices, const ivector& budgets, const itable& transCostsLeader, const itable& transCostsFollower, const ivector& followerPricesUB, const std::optional<ivector>& startSolution = std::nullopt);
};