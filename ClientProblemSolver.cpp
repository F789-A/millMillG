#include "ClientProblemSolver.h"

#include <tuple>
#include <limits>

std::tuple<int, int, ivector, ivector> SolveClientProblem(const ivector& leaderPrice, 
	const ivector& followerPrice, 
	const ivector& budgets, 
	const itable& transCostsLeader, 
	const itable& transCostsFollower)
{
	int leaderIncome = 0;
	int followerIncome = 0;
	ivector client—hoice(budgets.size(), 0);
	ivector clientFacility(budgets.size(), -1);
	for (int j = 0; j < budgets.size(); ++j)
	{
		int leaderBestFacility = -1;
		int minLeaderCost = std::numeric_limits<int>::max();
		for (int i = 0; i < transCostsLeader.size(); ++i)
		{
			int tmpMinLeaderCost = transCostsLeader[i][j] + leaderPrice[i];
			if (budgets[j] - tmpMinLeaderCost >= 0
				&& (minLeaderCost > tmpMinLeaderCost ||
					(minLeaderCost == tmpMinLeaderCost && (leaderBestFacility == -1 || leaderPrice[i] > leaderPrice[leaderBestFacility]))))
			{
				minLeaderCost = tmpMinLeaderCost;
				leaderBestFacility = i;
			}
		}
		int followerBestFacility = -1;
		int minFollowerCost = std::numeric_limits<int>::max();
		for (int i = 0; i < transCostsFollower.size(); ++i)
		{
			int tmpMinFollowerCost = transCostsFollower[i][j] + followerPrice[i];
			if (budgets[j] - tmpMinFollowerCost >= 0
				&& (minFollowerCost > tmpMinFollowerCost ||
					(minFollowerCost == tmpMinFollowerCost && (followerBestFacility == -1 || followerPrice[i] > followerPrice[followerBestFacility]))))
			{
				minFollowerCost = tmpMinFollowerCost;
				followerBestFacility = i;
			}
		}
		if (minLeaderCost <= minFollowerCost && leaderBestFacility >= 0)
		{
			leaderIncome += leaderPrice[leaderBestFacility];
			client—hoice[j] = 1;
			clientFacility[j] = leaderBestFacility;
		}
		else if (minLeaderCost > minFollowerCost && followerBestFacility >= 0)
		{
			followerIncome += followerPrice[followerBestFacility];
			client—hoice[j] = -1;
			clientFacility[j] = followerBestFacility;
		}
	}
	return std::make_tuple(leaderIncome, followerIncome, client—hoice, clientFacility);
}

std::tuple<int, ivector, ivector> SolveClientOneLevelProblem(const ivector& prices,
	const ivector& budgets,
	const itable& transCosts)
{
	int income = 0;
	ivector client—hoice(budgets.size(), 0);
	ivector clientFacility(budgets.size(), -1);
	for (int j = 0; j < budgets.size(); ++j)
	{
		int bestFacility = -1;
		int minCost = std::numeric_limits<int>::max();
		for (int i = 0; i < transCosts.size(); ++i)
		{
			int tmpMinLeaderCost = transCosts[i][j] + prices[i];
			if (budgets[j] - tmpMinLeaderCost >= 0
				&& (minCost > tmpMinLeaderCost ||
					(minCost == tmpMinLeaderCost && (bestFacility == -1 || prices[i] > prices[bestFacility]))))
			{
				minCost = tmpMinLeaderCost;
				bestFacility = i;
			}
		}
		if (bestFacility >= 0)
		{
			income += prices[bestFacility];
			client—hoice[j] = 1;
			clientFacility[j] = bestFacility;
		}
	}
	return std::make_tuple(income, client—hoice, clientFacility);
}

std::pair<int, int> SolveClientProblemOptimized(const ivector& leaderPrice,
	const ivector& followerPrice,
	const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower)
{
	int leaderIncome = 0;
	int followerIncome = 0;
	for (int j = 0; j < budgets.size(); ++j)
	{
		int leaderBestFacility = -1;
		int minLeaderCost = std::numeric_limits<int>::max();
		for (int i = 0; i < transCostsLeader.size(); ++i)
		{
			int tmpMinLeaderCost = transCostsLeader[i][j] + leaderPrice[i];
			if (budgets[j] - tmpMinLeaderCost >= 0
				&& (minLeaderCost > tmpMinLeaderCost ||
					(minLeaderCost == tmpMinLeaderCost && (leaderBestFacility == -1 || leaderPrice[i] > leaderPrice[leaderBestFacility]))))
			{
				minLeaderCost = tmpMinLeaderCost;
				leaderBestFacility = i;
			}
		}
		int followerBestFacility = -1;
		int minFollowerCost = std::numeric_limits<int>::max();
		for (int i = 0; i < transCostsFollower.size(); ++i)
		{
			int tmpMinFollowerCost = transCostsFollower[i][j] + followerPrice[i];
			if (budgets[j] - tmpMinFollowerCost >= 0
				&& (minFollowerCost > tmpMinFollowerCost ||
					(minFollowerCost == tmpMinFollowerCost && (followerBestFacility == -1 || followerPrice[i] > followerPrice[followerBestFacility]))))
			{
				minFollowerCost = tmpMinFollowerCost;
				followerBestFacility = i;
			}
		}
		if (minLeaderCost <= minFollowerCost && leaderBestFacility >= 0)
		{
			leaderIncome += leaderPrice[leaderBestFacility];
		}
		else if (minLeaderCost > minFollowerCost && followerBestFacility >= 0)
		{
			followerIncome += followerPrice[followerBestFacility];
		}
	}
	return std::make_pair(leaderIncome, followerIncome);
}

int SolveClientOneLevelProblemOptimized(const ivector& prices,
	const ivector& budgets,
	const itable& transCosts)
{
	int income = 0;
	for (int j = 0; j < budgets.size(); ++j)
	{
		int bestFacility = -1;
		int minCost = std::numeric_limits<int>::max();
		for (int i = 0; i < transCosts.size(); ++i)
		{
			int tmpMinLeaderCost = transCosts[i][j] + prices[i];
			if (budgets[j] - tmpMinLeaderCost >= 0
				&& (minCost > tmpMinLeaderCost ||
					(minCost == tmpMinLeaderCost && (bestFacility == -1 || prices[i] > prices[bestFacility]))))
			{
				minCost = tmpMinLeaderCost;
				bestFacility = i;
			}
		}
		if (bestFacility >= 0)
		{
			income += prices[bestFacility];
		}
	}
	return income;
}