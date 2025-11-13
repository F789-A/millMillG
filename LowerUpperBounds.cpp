#include "LowerUpperBounds.h"
#include "FollowerExactSolver.h"
#include <algorithm>
#include "gurobi_c++.h"

static GRBEnv env = GRBEnv();

std::tuple<int, std::chrono::milliseconds> LowerBoundUM(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const std::chrono::milliseconds timeLimit)
{
	std::chrono::high_resolution_clock timer;
	auto startTime = timer.now();

	int leaderUB = *std::max_element(leaderPricesUB.begin(), leaderPricesUB.end());
	int leaderIncome = 0;
	std::vector<int> prices(leaderPricesUB.size());
	for (int p = 1; p < leaderUB; ++p)
	{
		auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
		if (deltaTime > timeLimit)
		{
			return std::make_tuple(leaderIncome, timeLimit);
		}

		std::fill(prices.begin(), prices.end(), p);
		auto [leaderNewIncome, _, __] = GurobiSolver::SolveCooperativeProblem(prices, budgets, transCostsLeader, transCostsFollower, followerPricesUB);
		leaderIncome = std::max(leaderIncome, leaderNewIncome);
	}

	auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
	return std::make_tuple(leaderIncome, deltaTime);
}

std::tuple<int, std::chrono::milliseconds> LowerBoundMD(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const std::chrono::milliseconds timeLimit)
{
	std::chrono::high_resolution_clock timer;
	auto startTime = timer.now();

    const int facilitiesCount = leaderPricesUB.size();
    const int clientsCount = budgets.size();
    auto idx = [clientsCount](int i, int j) {return i * clientsCount + j; };

    GRBModel model = GRBModel(env);
    model.set(GRB_IntParam_OutputFlag, 0);
    model.set(GRB_IntAttr_ModelSense, GRB_MAXIMIZE);

    GRBVar* p = model.addVars(NULL, NULL, NULL, std::vector<char>(facilitiesCount, GRB_INTEGER).data(), NULL, facilitiesCount);
    GRBVar* x = model.addVars(NULL, NULL, NULL, std::vector<char>(facilitiesCount * clientsCount, GRB_BINARY).data(), NULL, facilitiesCount * clientsCount);
    GRBVar* z = model.addVars(NULL, NULL, std::vector<double>(facilitiesCount * clientsCount, 1.0).data(), std::vector<char>(facilitiesCount * clientsCount, GRB_INTEGER).data(), NULL, facilitiesCount * clientsCount);
    for (int j = 0; j < clientsCount; ++j) {
        GRBLinExpr dtot = 0;
        for (int i = 0; i < facilitiesCount; ++i)
            dtot += (x[idx(i, j)] * (budgets[j] - transCostsLeader[i][j]) - z[idx(i, j)]);
        model.addConstr(dtot, GRB_GREATER_EQUAL, 0.0);
    }


    for (int k = 0; k < facilitiesCount; ++k)
        for (int j = 0; j < clientsCount; ++j) {
            GRBLinExpr dtot = 0;
            for (int i = 0; i < facilitiesCount; ++i)
                dtot += (x[idx(i, j)] * transCostsLeader[i][j] + z[idx(i, j)]);
            model.addConstr(transCostsLeader[k][j] + p[k] - dtot, GRB_GREATER_EQUAL, 0.0);
        }

    for (int i = 0; i < facilitiesCount; ++i)
        for (int j = 0; j < clientsCount; ++j) {
            model.addConstr((1 - x[idx(i, j)]) * leaderPricesUB[i] - z[idx(i, j)] + p[i], GRB_GREATER_EQUAL, 0.0);
            model.addConstr((1 - x[idx(i, j)]) * leaderPricesUB[i] + z[idx(i, j)] - p[i], GRB_GREATER_EQUAL, 0.0);
            model.addConstr(z[idx(i, j)] - x[idx(i, j)] * leaderPricesUB[i], GRB_LESS_EQUAL, 0.0);
        }

    for (int j = 0; j < clientsCount; ++j) {
        GRBLinExpr dtot = 0;
        for (int i = 0; i < facilitiesCount; ++i)
            dtot += x[idx(i, j)];
        model.addConstr(dtot, GRB_LESS_EQUAL, 1.0);
    }

	//differ from other
	std::vector<int> minCostFollower(clientsCount, std::numeric_limits<int>::max());
	for (int j = 0; j < clientsCount; ++j)
		for (int i = 0; i < followerPricesUB.size(); ++i)
			minCostFollower[j] = std::min(minCostFollower[j], transCostsFollower[i][j]);

	for (int i = 0; i < facilitiesCount; ++i)
		for (int j = 0; j < clientsCount; ++j) {
			model.addConstr(z[idx(i, j)], GRB_LESS_EQUAL, std::max(minCostFollower[j] - transCostsLeader[i][j], 0)); // TODO +1?
		}
	//

    model.optimize();

    delete[] p;
    delete[] x;
    delete[] z;

    int leaderIncome = std::lround(model.get(GRB_DoubleAttr_ObjVal));

	auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
	return std::make_tuple(leaderIncome, deltaTime);
}

std::tuple<int, std::chrono::milliseconds> UpperBoundHP(const ivector& budgets,
	const itable& transCostsLeader,
	const itable& transCostsFollower,
	const ivector& leaderPricesUB,
	const ivector& followerPricesUB,
	const std::chrono::milliseconds timeLimit)
{
	std::chrono::high_resolution_clock timer;
	auto startTime = timer.now();

	try 
	{
		auto [leaderIncome, _] = GurobiSolver::SolveSingleLevelProblem(budgets, transCostsLeader, leaderPricesUB, std::nullopt, std::nullopt);

		auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
		return std::make_tuple(leaderIncome, deltaTime);
	}
	catch (...)
	{
		auto deltaTime = std::chrono::duration_cast<std::chrono::milliseconds>(timer.now() - startTime);
		return std::make_tuple(0, std::chrono::milliseconds(3600 * 1000));
	}
}