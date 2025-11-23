#include "LeaderVnd.h"

#include "FollowerExactSolver.h"
#include "ScipFollowerExactSolver.h"
#include "FollowerVnd.h"
#include "FlipIterator.h"

#include <tuple>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <iostream>

std::tuple<int, std::chrono::milliseconds> LeaderVnd(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const int flipCountL,
	const int flipCountF,
	const VndMode vndMode,
	const StackMode stackMode,
	const std::chrono::milliseconds timeLimit)
{
	std::chrono::high_resolution_clock timer;
	auto startTime = timer.now();

	ivector leaderPrices = leaderPricesUB;
	for (auto& l : leaderPrices)
	{
		l /= 2;
	}

	auto [leaderIncome, followerIncome, followerPrices] = ScipSolver::SolveCooperativeProblem(leaderPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB);

	int stackSize = 1;
	if (stackMode == StackMode::NoStack)
		stackSize = 1;
	else if (stackMode == StackMode::LimitedStack)
		stackSize = std::lroundf(leaderPricesUB.size() * 1.5f);
	else if (stackMode == StackMode::UnlimitedStack)
		stackSize = std::numeric_limits<int>::max();

	int k = 1;
	while (k <= flipCountL)
	{
		std::vector<std::tuple<int, ivector, ivector>> stack;
		auto insertInStackIfNeed = [&stack, stackSize](int pseudoLeaderIncome, const ivector& leaderNewPrices, const ivector& followerPrice)
		{
			if (stack.size() < stackSize)
			{
				stack.push_back(std::make_tuple(pseudoLeaderIncome, leaderNewPrices, followerPrice));
			}
			else
			{
				int minEl = 0;
				for (int i = 1; i < stack.size(); ++i)
				{
					if (std::get<0>(stack[minEl]) > std::get<0>(stack[i]))
					{
						minEl = i;
					}
				}
				if (std::get<0>(stack[minEl]) < pseudoLeaderIncome)
				{
					stack[minEl] = std::make_tuple(pseudoLeaderIncome, leaderNewPrices, followerPrice);
				}
			}
		};

		for (FlipIterator flipIterator(leaderPrices, k, leaderPricesUB); !flipIterator.End(); ++flipIterator)
		{
			auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
			if (deltaTime > timeLimit)
			{
				return std::make_tuple(leaderIncome, timeLimit);
			}

			const std::vector<int>& tmpLeaderPrices = *flipIterator;
			auto [pseudoLeaderIncome, _, tmpFollowerPrices] = FollowerVnd(tmpLeaderPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB, followerPrices, flipCountF, vndMode);
			insertInStackIfNeed(pseudoLeaderIncome, tmpLeaderPrices, tmpFollowerPrices);
		}

		std::sort(stack.begin(), stack.end(), [](const std::tuple<float, ivector, ivector>& a,
			const std::tuple<float, ivector, ivector>& b)
			{
				return std::get<0>(a) > std::get<0>(b);
			}
		);

		bool improved = false;
		for (auto& [leaderPseudoIncome, leaderNewPrices, followerHint] : stack)
		{
			auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
			if (deltaTime > timeLimit)
			{
				return std::make_tuple(leaderIncome, timeLimit);
			}
			auto [leaderIncomeOnRecord, followerIncomeOnRecord, followerPricesOnRecord] = GurobiSolver::SolveCooperativeProblem(leaderNewPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB, followerHint);

			if (leaderIncomeOnRecord > leaderIncome)
			{
				std::cout <<  "------------------------" << std::endl;
				for (auto p : leaderNewPrices)
					std::cout << p << " ";
				for (auto p : followerPricesOnRecord)
					std::cout << p << " ";
				std::cout << std::endl;
				for (auto p : leaderNewPrices)
					std::cout << p << " ";
				std::cout << std::endl;
				std::cout << leaderIncomeOnRecord << " " << followerIncomeOnRecord << std::endl;
				leaderPrices = leaderNewPrices;
				leaderIncome = leaderIncomeOnRecord;
				followerPrices = followerPricesOnRecord;
				improved = true;
				break;
			}
			if (leaderIncomeOnRecord == leaderPseudoIncome)
			{
				break;
			}
		}

		if (improved)
		{
			k = 1;
		}
		else
		{
			++k;
		}

	}

	auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
	return std::make_tuple(leaderIncome, deltaTime);
}

std::tuple<int, std::chrono::milliseconds> LeaderVnd(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const int flipCountL,
	const std::chrono::milliseconds timeLimit)
{
	std::chrono::high_resolution_clock timer;
	auto startTime = timer.now();

	ivector leaderPrices = leaderPricesUB;
	for (auto& l : leaderPrices)
	{
		l /= 2;
	}

	int leaderIncome = 0;

	int k = 1;
	while (k <= flipCountL)
	{
		int leaderIncomeOnRecord = 0;
		ivector leaderPricesOnRecord;

		for (FlipIterator flipIterator(leaderPrices, k, leaderPricesUB); !flipIterator.End(); ++flipIterator)
		{
			auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
			if (deltaTime > timeLimit)
			{
				return std::make_tuple(leaderIncome, timeLimit);
			}

			const ivector& tmpLeaderPrices = *flipIterator;
			auto [tmpLeaderIncome, _, __] = GurobiSolver::SolveCooperativeProblem(tmpLeaderPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB);

			if (tmpLeaderIncome > leaderIncomeOnRecord)
			{
				leaderPricesOnRecord = tmpLeaderPrices;
				leaderIncomeOnRecord = tmpLeaderIncome;
				k = 1;
			}
		}

		if (leaderIncomeOnRecord > leaderIncome)
		{
			leaderPrices = leaderPricesOnRecord;
			leaderIncome = leaderIncomeOnRecord;
			k = 1;
		}
		else
		{
			++k;
		}
	}

	auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
	return std::make_tuple(leaderIncome, deltaTime);
}