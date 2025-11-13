#include "FollowerExactSolver.h"

#include "ClientProblemSolver.h"

#include "gurobi_c++.h"

namespace GurobiSolver
{
static GRBEnv env = GRBEnv(true);

std::tuple<int, ivector> SolveSingleLevelProblem(const ivector& budgets, const itable& transCosts, const ivector& pricesUB, 
    const std::optional<ivector>& startSolution, std::optional<double> timeLimitSec)
{
    const int facilitiesCount = pricesUB.size();
    const int clientsCount = budgets.size();
    auto idx = [clientsCount](int i, int j) {return i * clientsCount + j; };

    GRBModel model = GRBModel(env);
    model.set(GRB_IntParam_OutputFlag, 0);
    model.set(GRB_IntAttr_ModelSense, GRB_MAXIMIZE);
    if (timeLimitSec)
    {
        model.set(GRB_DoubleParam_TimeLimit, *timeLimitSec);
    }

    GRBVar* p = model.addVars(NULL, NULL, NULL, std::vector<char>(facilitiesCount, GRB_INTEGER).data(), NULL, facilitiesCount);
    GRBVar* x = model.addVars(NULL, NULL, NULL, std::vector<char>(facilitiesCount * clientsCount, GRB_BINARY).data(), NULL, facilitiesCount * clientsCount);
    GRBVar* z = model.addVars(NULL, NULL, std::vector<double>(facilitiesCount * clientsCount, 1.0).data(), std::vector<char>(facilitiesCount * clientsCount, GRB_INTEGER).data(), NULL, facilitiesCount * clientsCount);
    for (int j = 0; j < clientsCount; ++j) {
        GRBLinExpr dtot = 0;
        for (int i = 0; i < facilitiesCount; ++i)
            dtot += (x[idx(i, j)] * (budgets[j] - transCosts[i][j]) - z[idx(i, j)]);
        model.addConstr(dtot, GRB_GREATER_EQUAL, 0.0);
    }
       

    for (int k = 0; k < facilitiesCount; ++k)
        for (int j = 0; j < clientsCount; ++j) {
            GRBLinExpr dtot = 0;
            for (int i = 0; i < facilitiesCount; ++i)
                dtot += (x[idx(i, j)] * transCosts[i][j] + z[idx(i, j)]);
            model.addConstr(transCosts[k][j] + p[k] - dtot, GRB_GREATER_EQUAL, 0.0);
        }

    for (int i = 0; i < facilitiesCount; ++i)
        for (int j = 0; j < clientsCount; ++j) {
            model.addConstr((1 - x[idx(i, j)]) * pricesUB[i] - z[idx(i, j)] + p[i], GRB_GREATER_EQUAL, 0.0);
            model.addConstr((1 - x[idx(i, j)]) * pricesUB[i] + z[idx(i, j)] - p[i], GRB_GREATER_EQUAL, 0.0);
            model.addConstr(z[idx(i, j)] - x[idx(i, j)] * pricesUB[i], GRB_LESS_EQUAL, 0.0);
        }

    for (int j = 0; j < clientsCount; ++j) {
        GRBLinExpr dtot = 0;
        for (int i = 0; i < facilitiesCount; ++i)
            dtot += x[idx(i, j)];
        model.addConstr(dtot, GRB_LESS_EQUAL, 1.0);
    }

    if (startSolution) 
    {
        auto [_, clientÑhoice, clientFacility] = SolveClientOneLevelProblem(*startSolution, budgets, transCosts);
        for (int i = 0; i < facilitiesCount; ++i)
        {
            p[i].set(GRB_DoubleAttr_Start, (*startSolution)[i]);
            for (int j = 0; j < clientsCount; ++j)
            {
                if (clientÑhoice[j] == 1 && clientFacility[j] == i) {
                    x[idx(i, j)].set(GRB_DoubleAttr_Start, 1);
                    z[idx(i, j)].set(GRB_DoubleAttr_Start, (*startSolution)[i]);
                }
                else
                {
                    x[idx(i, j)].set(GRB_DoubleAttr_Start, 0.0);
                    z[idx(i, j)].set(GRB_DoubleAttr_Start, 0.0);
                }
            }
        }
    }

    model.optimize();

    if (model.get(GRB_IntAttr_Status) == 9) // timeLimit
    {
        throw std::exception();
    }

    std::vector<int> prices(facilitiesCount);
    for (int i = 0; i < facilitiesCount; ++i)
        prices[i] = std::lround(p[i].get(GRB_DoubleAttr_X));

    delete[] p;
    delete[] x;
    delete[] z;

    return std::make_tuple(std::lround(model.get(GRB_DoubleAttr_ObjVal)), prices);
}
    

std::tuple<int, int, ivector> SolveCooperativeProblem(const ivector& leaderPrices, const ivector& budgets, const itable& transCostsLeader, const itable& transCostsFollower, const ivector& followerPricesUB, const std::optional<ivector>& startSolution)
{
    int followerFacilitiesCount = followerPricesUB.size();
    int leaderFacilitiesCount = leaderPrices.size();
    int allFacilitiesCount = followerFacilitiesCount + leaderFacilitiesCount;
    int clientsCount = budgets.size();
    auto idx = [&](int i, int j) {return i * clientsCount + j; };

    auto reformulatedBudgets = budgets;
    for (int j = 0; j < clientsCount; ++j)
        for (int i = 0; i < leaderFacilitiesCount; ++i)
            if (budgets[j] - (transCostsLeader[i][j] + leaderPrices[i]) >= 0)
                reformulatedBudgets[j] = std::min(reformulatedBudgets[j], transCostsLeader[i][j] + leaderPrices[i] - 1);

    auto [followerIncome, followerStartPrices] = SolveSingleLevelProblem(reformulatedBudgets, transCostsFollower, followerPricesUB, startSolution);

    GRBModel model = GRBModel(env);
    model.set(GRB_IntParam_OutputFlag, 0);
    model.set(GRB_IntAttr_ModelSense, GRB_MAXIMIZE);

    std::vector<double> objArr(allFacilitiesCount * clientsCount, 0.0);
    for (int i = followerFacilitiesCount; i < allFacilitiesCount; ++i)
        for (int j = 0; j < clientsCount; ++j)
            objArr[idx(i, j)] = leaderPrices[i - followerFacilitiesCount];

    GRBVar* p = model.addVars(NULL, NULL, NULL, std::vector<char>(followerFacilitiesCount, GRB_INTEGER).data(), NULL, followerFacilitiesCount);
    GRBVar* x = model.addVars(NULL, NULL, objArr.data(), std::vector<char>(allFacilitiesCount * clientsCount, GRB_BINARY).data(), NULL, allFacilitiesCount * clientsCount);
    GRBVar* z = model.addVars(NULL, NULL, NULL, std::vector<char>(followerFacilitiesCount * clientsCount, GRB_INTEGER).data(), NULL, followerFacilitiesCount * clientsCount);

    GRBLinExpr dtot = 0;
    for (int i = 0; i < followerFacilitiesCount; ++i)
        for (int j = 0; j < clientsCount; ++j)
            dtot += z[idx(i, j)];
    model.addConstr(dtot, GRB_EQUAL, followerIncome);
    
    for (int j = 0; j < clientsCount; ++j) {
        GRBLinExpr dtot = 0;
        for (int i = 0; i < followerFacilitiesCount; ++i)
            dtot += x[idx(i, j)] * (budgets[j] - transCostsFollower[i][j]) - z[idx(i, j)];
        for (int i = followerFacilitiesCount; i < allFacilitiesCount; ++i)
            dtot += x[idx(i, j)] * (budgets[j] - transCostsLeader[i - followerFacilitiesCount][j]) - x[idx(i, j)] * leaderPrices[i - followerFacilitiesCount];
        model.addConstr(dtot, GRB_GREATER_EQUAL, 0.0);
    }

    for (int k = 0; k < followerFacilitiesCount; ++k)
        for (int j = 0; j < clientsCount; ++j) {
            GRBLinExpr dtot = transCostsFollower[k][j] + p[k];
            for (int i = 0; i < followerFacilitiesCount; ++i)
                dtot -= x[idx(i, j)] * transCostsFollower[i][j] + z[idx(i, j)];
            for (int i = followerFacilitiesCount; i < allFacilitiesCount; ++i)
                dtot -= x[idx(i, j)] * transCostsLeader[i - followerFacilitiesCount][j] + x[idx(i, j)] * leaderPrices[i - followerFacilitiesCount];
            model.addConstr(dtot, GRB_GREATER_EQUAL, 0.0);
        }
      
    for (int k = followerFacilitiesCount; k < allFacilitiesCount; ++k)
        for (int j = 0; j < clientsCount; ++j) {
            GRBLinExpr dtot = transCostsLeader[k - followerFacilitiesCount][j] + leaderPrices[k - followerFacilitiesCount];
            for (int i = 0; i < followerFacilitiesCount; ++i)
                dtot -= x[idx(i, j)] * transCostsFollower[i][j] + z[idx(i, j)];
            for (int i = followerFacilitiesCount; i < allFacilitiesCount; ++i)
                dtot -= x[idx(i, j)] * transCostsLeader[i - followerFacilitiesCount][j] + x[idx(i, j)] * leaderPrices[i - followerFacilitiesCount];
            model.addConstr(dtot, GRB_GREATER_EQUAL, 0.0);
        }

    for (int i = 0; i < followerFacilitiesCount; ++i)
        for (int j = 0; j < clientsCount; ++j) {
            model.addConstr((1 - x[idx(i, j)]) * followerPricesUB[i] - z[idx(i, j)] + p[i], GRB_GREATER_EQUAL, 0.0);
            model.addConstr((1 - x[idx(i, j)]) * followerPricesUB[i] + z[idx(i, j)] - p[i], GRB_GREATER_EQUAL, 0.0);
            model.addConstr(z[idx(i, j)] - x[idx(i, j)] * followerPricesUB[i], GRB_LESS_EQUAL, 0.0);
        }

    for (int j = 0; j < clientsCount; ++j) {
        GRBLinExpr dtot = 0;
        for (int i = 0; i < allFacilitiesCount; ++i)
            dtot += x[idx(i, j)];
        model.addConstr(dtot, GRB_LESS_EQUAL, 1.0);
    }
        

    //clients cooperates with leader
    ivector leaderBestOffer(clientsCount, std::numeric_limits<int>::max());
    for (int j = 0; j < clientsCount; ++j)
        for (int i = followerFacilitiesCount; i < allFacilitiesCount; ++i)
            if (budgets[j] - transCostsLeader[i - followerFacilitiesCount][j] - leaderPrices[i - followerFacilitiesCount] >= 0)
                leaderBestOffer[j] = std::min(leaderBestOffer[j], transCostsLeader[i - followerFacilitiesCount][j] + leaderPrices[i - followerFacilitiesCount]);

    for (int j = 0; j < clientsCount; ++j) {
        if (leaderBestOffer[j] == std::numeric_limits<int>::max())
            continue;
        for (int i = 0; i < followerFacilitiesCount; ++i)
            model.addConstr(z[idx(i, j)], GRB_LESS_EQUAL, std::max(0, leaderBestOffer[j] - transCostsFollower[i][j] - 1));
    }
    // 
    
    auto [_, __, clientÑhoice, clientFacility] = SolveClientProblem(leaderPrices, followerStartPrices, budgets, transCostsLeader, transCostsFollower);
    for (int i = 0; i < followerFacilitiesCount; ++i) {
        p[i].set(GRB_DoubleAttr_Start, followerStartPrices[i]);
        for (int j = 0; j < clientsCount; ++j)
        {
            if (clientÑhoice[j] == -1 && clientFacility[j] == i) {
                x[idx(i, j)].set(GRB_DoubleAttr_Start, 1);
                z[idx(i, j)].set(GRB_DoubleAttr_Start, followerStartPrices[i]);
            }
            else {
                x[idx(i, j)].set(GRB_DoubleAttr_Start, 0.0);
                z[idx(i, j)].set(GRB_DoubleAttr_Start, 0.0);
            }
        }
    }
    for (int i = followerFacilitiesCount; i < allFacilitiesCount; ++i) {
        for (int j = 0; j < clientsCount; ++j)
        {
            if (clientÑhoice[j] == 1 && clientFacility[j] == i) {
                x[idx(i, j)].set(GRB_DoubleAttr_Start, 1);
            }
            else {
                x[idx(i, j)].set(GRB_DoubleAttr_Start, 0.0);
            }
        }
    }

    model.optimize();

    std::vector<int> prices(followerFacilitiesCount);
    for (int i = 0; i < followerFacilitiesCount; ++i)
        prices[i] = std::lround(p[i].get(GRB_DoubleAttr_X));

    delete[] p;
    delete[] x;
    delete[] z;

    return std::make_tuple(std::lround(model.get(GRB_DoubleAttr_ObjVal)), followerIncome, prices);
}
};