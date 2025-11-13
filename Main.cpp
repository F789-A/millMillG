#include <vector>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>

#include <cassert>

#include <stdio.h>
#include <ctime>

#include "LeaderVnd.h"
#include "LowerUpperBounds.h"

#pragma warning(disable : 4996)

std::vector<std::string> SplitAndDelSpace(const std::string& strIn, const char sep)
{
	std::vector<std::string> res;
	std::string str = "";
	for (auto st : strIn)
	{
		if (st == sep)
		{
			res.push_back(str);
			str = "";
		}
		else if (st != ' ')
		{
			str.push_back(st);
		}
	}
	if (!str.empty())
	{
		res.push_back(str);
	}
	return res;
}

std::tuple<ivector, itable, itable, ivector, ivector> ReadInstance(const std::string& path, int leaderFacilityCount, int followerCount, int clientCount)
{
	std::ifstream file(path);

	std::string input;
	int m = 0;
	int n = 0;
	int r = 0;
	file >> m;
	file >> n;
	file >> r;

	assert(leaderFacilityCount + followerCount <= m && clientCount <= n);

	int f;
	itable costsLeader = itable(leaderFacilityCount, ivector(clientCount));
	for (int i = 0; i < leaderFacilityCount; ++i)
	{
		for (int j = 0; j < clientCount; ++j)
		{
			file >> costsLeader[i][j];
		}
		for (int j = clientCount; j < n; ++j)
		{
			file >> f;
		}
	}
	for (int i = leaderFacilityCount + followerCount; i < m; ++i)
	{
		for (int j = 0; j < n; ++j)
		{
			file >> f;
		}
	}
	itable costsFollower = itable(followerCount, ivector(clientCount));
	for (int i = 0; i < followerCount; ++i)
	{
		for (int j = 0; j < clientCount; ++j)
		{
			file >> costsFollower[followerCount - 1 - i][j];
		}
		for (int j = clientCount; j < n; ++j)
		{
			file >> f;
		}
	}
	ivector budgets = ivector(clientCount);
	for (int j = 0; j < clientCount; ++j)
	{
		file >> budgets[j];
	}

	ivector leaderUpperBound(leaderFacilityCount);
	for (int i = 0; i < leaderFacilityCount; ++i)
	{
		leaderUpperBound[i] = std::numeric_limits<int>::min();
		for (int j = 0; j < clientCount; ++j)
		{
			leaderUpperBound[i] = std::max(leaderUpperBound[i], std::max(0, budgets[j] - costsLeader[i][j]));
		}
	}

	ivector followerUpperBound(followerCount);
	for (int i = 0; i < followerCount; ++i)
	{
		followerUpperBound[i] = std::numeric_limits<int>::min();
		for (int j = 0; j < clientCount; ++j)
		{
			followerUpperBound[i] = std::max(followerUpperBound[i], std::max(0, budgets[j] - costsFollower[i][j]));
		}
	}

	return std::make_tuple(budgets, costsLeader, costsFollower, leaderUpperBound, followerUpperBound);
}

int main()
{
	const std::chrono::milliseconds timeLimit(3600 * 1000);

	std::ifstream input("input.txt");
	std::fstream output;

	std::vector<std::string> testPaths;
	std::vector<int> leaderFacCount; 
	std::vector<int> followerFacCount;
	std::vector<int> clientCount;
	std::string mode;

	std::string prevFileData;

	output.open("output.txt", std::ios_base::in);
	std::string line1;
	while (std::getline(output, line1))
	{
		prevFileData += line1;
	}
	output.close();

	auto Calc = [&]()
		{
			for (auto clCount : clientCount)
			{
				for (auto lfc : leaderFacCount)
				{
					for (auto ffc : followerFacCount)
					{
						for (const auto& inputFile : testPaths)
						{
							std::string key = mode + " " + std::to_string(clCount) + " " +
								std::to_string(lfc) + " " + std::to_string(ffc) + " " + inputFile;

							if (prevFileData.find(key) != std::string::npos)
							{
								continue;
							}

							time_t seconds = time(NULL);
							tm* timeinfo = localtime(&seconds);
							std::cout << asctime(timeinfo) << std::endl;

							auto [budgets, transCostLeader, transCostFollower, leaderUB, followerUB] = ReadInstance(inputFile, lfc, ffc, clCount);

							int income = 0;
							std::chrono::milliseconds time;

							if (mode == "VND_1_1_FI_I") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 1, VndMode::FirstImprove, StackMode::LimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "SCIP_LS_EX_I"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 1, VndMode::FirstImprove, StackMode::UnlimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_2_FI_I") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 2, VndMode::FirstImprove, StackMode::LimitedStack, timeLimit);
								income = _income;
								time = _time;
							}	
							else if (mode == "VND_2_1_FI_I"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 2, 1, VndMode::FirstImprove, StackMode::LimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_1_FI"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 1, VndMode::FirstImprove, StackMode::NoStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_2_FI"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 2, VndMode::FirstImprove, StackMode::NoStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_2_1_FI"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 2, 1, VndMode::FirstImprove, StackMode::NoStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_EX"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_EX_I"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 1, VndMode::FirstImprove, StackMode::UnlimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "MD"){
								auto [_income, _time] = LowerBoundMD(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "HP"){
								auto [_income, _time] = UpperBoundHP(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "UM"){
								auto [_income, _time] = LowerBoundUM(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_1_BI_I"){
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 1, VndMode::BestImprove, StackMode::LimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_2_BI_I") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 2, VndMode::BestImprove, StackMode::LimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_2_1_BI_I") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 2, 1, VndMode::BestImprove, StackMode::LimitedStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_1_BI") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 1, VndMode::BestImprove, StackMode::NoStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_1_2_BI") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 1, 2, VndMode::BestImprove, StackMode::NoStack, timeLimit);
								income = _income;
								time = _time;
							}
							else if (mode == "VND_2_1_BI") {
								auto [_income, _time] = LeaderVnd(budgets, transCostLeader, transCostFollower, leaderUB, followerUB, 2, 1, VndMode::BestImprove, StackMode::NoStack, timeLimit);
								income = _income;
								time = _time;
							}
							else
								assert(false);
	
							std::string result = std::to_string(income) + " " + std::to_string(time.count() / 1000.0f);
							std::cout << key << " " << result << std::endl;
							output.open("output.txt", std::ios_base::out | std::ios_base::app);
							output << key << " " << result << std::endl;
							output.close();
						}
					}
				}
			}
		};

	std::string line;
	while (std::getline(input, line))
	{
		auto args = SplitAndDelSpace(line, ',');
		if (args.size() > 1)
		{
			if (args[0] == "tests")
			{
				testPaths.clear();
				for (int i = 1; i < args.size(); ++i)
					testPaths.push_back(args[i]);
			}
			else if (args[0] == "clients")
			{
				clientCount.clear();
				for (int i = 1; i < args.size(); ++i)
					clientCount.push_back(std::stoi(args[i]));
			}
			else if (args[0] == "leader")
			{
				leaderFacCount.clear();
				for (int i = 1; i < args.size(); ++i)
					leaderFacCount.push_back(std::stoi(args[i]));
			}
			else if (args[0] == "follower")
			{
				followerFacCount.clear();
				for (int i = 1; i < args.size(); ++i)
					followerFacCount.push_back(std::stoi(args[i]));
			}
		}
		else if (args.size() == 1)
		{
			mode = args[0];
			Calc();
		}
	}

	return 0;
}