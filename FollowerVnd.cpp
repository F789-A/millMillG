#include "FollowerVnd.h"

#include "ClientProblemSolver.h"
#include "FlipIterator.h"
#include <tuple>
#include <limits>


std::tuple<int, int, ivector> FollowerVndBestImprove(const ivector& leaderPrices,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& followerPricesUB,
	const ivector& startPrices,
	const int flipCount)
{
	ivector reformulatedBudgets = budgets; // optimization
	for (int j = 0; j < budgets.size(); ++j)
		for (int i = 0; i < leaderPrices.size(); ++i)
			if (budgets[j] - (transCostsLeader[i][j] + leaderPrices[i]) >= 0)
				reformulatedBudgets[j] = std::min(reformulatedBudgets[j], transCostsLeader[i][j] + leaderPrices[i] - 1);

	ivector followerPrices = startPrices;
	int followerIncome = SolveClientOneLevelProblemOptimized(followerPrices, reformulatedBudgets, transCostsFollower);

	int k = 1;
	while (k <= flipCount)
	{
		ivector recordFollowerPrices = followerPrices;
		int recordFollowerIncome = followerIncome;

		for (FlipIterator flipIterator(followerPrices, k, followerPricesUB); !flipIterator.End(); ++flipIterator)
		{
			const std::vector<int>& tmpFollowerPrices = *flipIterator;

			auto followerIncomeTmp = SolveClientOneLevelProblemOptimized(tmpFollowerPrices, reformulatedBudgets, transCostsFollower);

			if (followerIncomeTmp > recordFollowerIncome)
			{
				recordFollowerPrices = tmpFollowerPrices;
				recordFollowerIncome = followerIncomeTmp;
			}
		}

		if (recordFollowerIncome > followerIncome)
		{
			followerPrices = recordFollowerPrices;
			followerIncome = recordFollowerIncome;
			k = 1;
		}
		else
		{
			k += 1;
		}
	}

	auto [leaderIncome, _] = SolveClientProblemOptimized(leaderPrices, followerPrices, budgets, transCostsLeader, transCostsFollower);

	return std::make_tuple(leaderIncome, followerIncome, followerPrices);
}

std::tuple<int, int, ivector> FollowerVndFirstImprove(const ivector& leaderPrices,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& followerPricesUB,
	const ivector& startPrices,
	const int flipCount)
{
	ivector reformulatedBudgets = budgets; // optimization
	for (int j = 0; j < budgets.size(); ++j)
		for (int i = 0; i < leaderPrices.size(); ++i)
			if (budgets[j] - (transCostsLeader[i][j] + leaderPrices[i]) >= 0)
				reformulatedBudgets[j] = std::min(reformulatedBudgets[j], transCostsLeader[i][j] + leaderPrices[i] - 1);

	ivector followerPrices = startPrices;
	int followerIncome = SolveClientOneLevelProblemOptimized(followerPrices, reformulatedBudgets, transCostsFollower);

	int k = 1;
	while (k <= flipCount)
	{
		bool breaked = false;
		for (FlipIterator flipIterator(followerPrices, k, followerPricesUB); !flipIterator.End(); ++flipIterator)
		{
			const std::vector<int>& tmpFollowerPrices = *flipIterator;

			auto followerIncomeTmp = SolveClientOneLevelProblemOptimized(tmpFollowerPrices, reformulatedBudgets, transCostsFollower);

			if (followerIncomeTmp > followerIncome)
			{
				followerPrices = tmpFollowerPrices;
				followerIncome = followerIncomeTmp;
				k = 1;
				breaked = true;
				break;
			}
		}

		if (!breaked)
		{
			k += 1;
		}
	}

	auto [leaderIncome, _] = SolveClientProblemOptimized(leaderPrices, followerPrices, budgets, transCostsLeader, transCostsFollower);

	return std::make_tuple(leaderIncome, followerIncome, followerPrices);
}

std::tuple<int, int, ivector> FollowerVnd(const ivector& leaderPrices,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& followerPricesUB,
	const ivector& startPrices,
	const int flipCount,
	const VndMode mode)
{
	if (mode == VndMode::BestImprove)
	{
		return FollowerVndBestImprove(leaderPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB, startPrices, flipCount);
	}
	else if (mode == VndMode::FirstImprove)
	{
		return FollowerVndFirstImprove(leaderPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB, startPrices, flipCount);
	}
}