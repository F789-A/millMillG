#include "ScipFollowerExactSolver.h"

#include "Subset.h"

#include <scip/scip.h>
#include <scip/scipdefplugins.h>

#include <iomanip>
#include <iostream>
#include <algorithm>
#include "ClientProblemSolver.h"

namespace ScipSolver
{
	SCIP_RETCODE SolveSingleLevelProblemInternal(const ivector& budgets, const itable& transCosts, const ivector& pricesUB, const std::optional<ivector>& startSolution,
		std::tuple<int, ivector>& output, std::optional<double> timeLimitSec = std::nullopt)
	{
		SCIP* scip = nullptr;
		SCIP_CALL(SCIPcreate(&scip));
		SCIP_CALL(SCIPincludeDefaultPlugins(scip));
		SCIPsetMessagehdlrQuiet(scip, true);
		SCIP_CALL(SCIPcreateProbBasic(scip, "lower"));
		SCIP_CALL(SCIPsetObjsense(scip, SCIP_OBJSENSE_MAXIMIZE));

		int clientsCount = budgets.size();
		int followerFacilityCount = transCosts.size();

		std::vector<SCIP_CONS*> constraints;
		constraints.reserve(2 * clientsCount + 4 * clientsCount * followerFacilityCount);
		std::vector<std::vector<SCIP_VAR*>> z_ij(followerFacilityCount, std::vector<SCIP_VAR*>(clientsCount, nullptr));
		std::vector<std::vector<SCIP_VAR*>> x_ij(followerFacilityCount, std::vector<SCIP_VAR*>(clientsCount, nullptr));
		std::vector<SCIP_VAR*> p_i(followerFacilityCount, nullptr);
		for (auto& z_i : z_ij)
		{
			for (auto& z : z_i)
			{
				SCIP_CALL(SCIPcreateVarBasic(scip, &z, "", 0.0, SCIPinfinity(scip), 1.0, SCIP_VARTYPE_INTEGER));
				SCIP_CALL(SCIPaddVar(scip, z));
			}
		}
		for (auto& x_i : x_ij)
		{
			for (auto& x : x_i)
			{
				SCIP_CALL(SCIPcreateVarBasic(scip, &x, "", 0.0, 1.0, 0.0, SCIP_VARTYPE_BINARY));
				SCIP_CALL(SCIPaddVar(scip, x));
			}
		}
		for (auto& p : p_i)
		{
			SCIP_CALL(SCIPcreateVarBasic(scip, &p, "", 0.0, SCIPinfinity(scip), 0.0, SCIP_VARTYPE_INTEGER));
			SCIP_CALL(SCIPaddVar(scip, p));
		}

		for (int j = 0; j < clientsCount; ++j)
		{
			constraints.push_back(nullptr);
			auto& cnstr = constraints.back();
			SCIP_CALL(SCIPcreateConsBasicLinear(scip, &cnstr, "", 0, nullptr, nullptr, 0.0, SCIPinfinity(scip)));
			for (int i = 0; i < followerFacilityCount; ++i)
			{
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, x_ij[i][j], budgets[j] - transCosts[i][j]));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, z_ij[i][j], -1.0));
			}
			SCIP_CALL(SCIPaddCons(scip, cnstr));
		}

		for (int j = 0; j < clientsCount; ++j)
		{
			for (int k = 0; k < followerFacilityCount; ++k)
			{
				constraints.push_back(nullptr);
				auto& cnstr = constraints.back();
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &cnstr, "", 0, nullptr, nullptr, -transCosts[k][j], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, p_i[k], 1.0));
				for (int i = 0; i < followerFacilityCount; ++i)
				{
					SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, x_ij[i][j], -transCosts[i][j]));
					SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, z_ij[i][j], -1.0));
				}
				SCIP_CALL(SCIPaddCons(scip, cnstr));
			}
		}

		for (int j = 0; j < clientsCount; ++j)
		{
			for (int i = 0; i < followerFacilityCount; ++i)
			{
				constraints.push_back(nullptr);
				auto& cnstr = constraints.back();
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &cnstr, "", 0, nullptr, nullptr, -pricesUB[i], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, p_i[i], 1.0));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, x_ij[i][j], -pricesUB[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, z_ij[i][j], -1.0));
				SCIP_CALL(SCIPaddCons(scip, cnstr));
			}

			for (int i = 0; i < followerFacilityCount; ++i)
			{
				constraints.push_back(nullptr);
				auto& cnstr = constraints.back();
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &cnstr, "", 0, nullptr, nullptr, -pricesUB[i], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, p_i[i], -1.0));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, x_ij[i][j], -pricesUB[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, z_ij[i][j], 1.0));
				SCIP_CALL(SCIPaddCons(scip, cnstr));
			}
		}

		for (int j = 0; j < clientsCount; ++j)
		{
			for (int i = 0; i < followerFacilityCount; ++i)
			{
				constraints.push_back(nullptr);
				auto& cnstr = constraints.back();
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &cnstr, "", 0, nullptr, nullptr, -SCIPinfinity(scip), 0.0));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, x_ij[i][j], -pricesUB[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, z_ij[i][j], 1.0));
				SCIP_CALL(SCIPaddCons(scip, cnstr));
			}
		}

		for (int j = 0; j < clientsCount; ++j)
		{
			constraints.push_back(nullptr);
			auto& cnstr = constraints.back();
			SCIP_CALL(SCIPcreateConsBasicLinear(scip, &cnstr, "", 0, nullptr, nullptr, -SCIPinfinity(scip), 1.0));
			for (int i = 0; i < followerFacilityCount; ++i)
			{
				SCIP_CALL(SCIPaddCoefLinear(scip, cnstr, x_ij[i][j], 1.0));
			}
			SCIP_CALL(SCIPaddCons(scip, cnstr));
		}

		if (startSolution.has_value())
		{
			SCIP_SOL* initSol = nullptr;
			SCIP_CALL(SCIPcreateSol(scip, &initSol, nullptr));
			auto [_, client—hoice, clientFacility] = SolveClientOneLevelProblem(*startSolution, budgets, transCosts);
			for (int i = 0; i < followerFacilityCount; ++i)
			{
				for (int j = 0; j < clientsCount; ++j)
				{
					if (client—hoice[j] == 1 && clientFacility[j] == i)
					{
						SCIP_CALL(SCIPsetSolVal(scip, initSol, z_ij[i][j], (*startSolution)[i]));
						SCIP_CALL(SCIPsetSolVal(scip, initSol, x_ij[i][j], 1));
					}
					else
					{
						SCIP_CALL(SCIPsetSolVal(scip, initSol, z_ij[i][j], 0.0));
						SCIP_CALL(SCIPsetSolVal(scip, initSol, x_ij[i][j], 0));
					}
				}
			}
			for (int k = 0; k < p_i.size(); ++k)
			{
				SCIP_CALL(SCIPsetSolVal(scip, initSol, p_i[k], (*startSolution)[k]));
			}
			SCIP_Bool stored = false;
			SCIP_CALL(SCIPaddSolFree(scip, &initSol, &stored));
			assert(stored);
		}

		SCIP_CALL(SCIPsolve(scip));
		SCIP_SOL* sol = SCIPgetBestSol(scip);

		assert(sol != nullptr);

		//puck data
		int followerIncome = std::lround(SCIPgetSolOrigObj(scip, sol));
		ivector followerPrices(followerFacilityCount);
		for (int i = 0; i < followerFacilityCount; ++i)
		{
			followerPrices[i] = std::lroundl(SCIPgetSolVal(scip, sol, p_i[i]));
		}
		output = std::tuple(followerIncome, followerPrices);

		for (auto& l : constraints)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& z_i : z_ij)
		{
			for (auto& z : z_i)
			{
				SCIP_CALL(SCIPreleaseVar(scip, &z));
			}
		}
		for (auto& x_i : x_ij)
		{
			for (auto& x : x_i)
			{
				SCIP_CALL(SCIPreleaseVar(scip, &x));
			}
		}
		for (auto& l : p_i)
		{
			SCIP_CALL(SCIPreleaseVar(scip, &l));
		}
		SCIP_CALL(SCIPfree(&scip));

		return SCIP_OKAY;
	}

	std::tuple<int, ivector> SolveSingleLevelProblem(const ivector& budgets, const itable& transCosts, const ivector& pricesUB, const std::optional<ivector>& startSolution, std::optional<double> timeLimitSec)
	{
		std::tuple<int, ivector> output;
		SolveSingleLevelProblemInternal(budgets, transCosts, pricesUB, startSolution, output, timeLimitSec);
		return output;
	}



	SCIP_RETCODE SolveCooperativeProblemInternal(const ivector& leaderPrices, const ivector& budgets, const itable& transCostsLeader, const itable& transCostsFollower,
		const ivector& followerPricesUB, const std::optional<ivector>& startSolution, std::tuple<int, int, ivector>& output)
	{
		const int leaderFacilityCount = transCostsLeader.size();
		const int followerFacilityCount = transCostsFollower.size();
		const int facilityCount = leaderFacilityCount + followerFacilityCount;
		const int clientsCount = budgets.size();
		auto toIdx = [clientsCount](int i, int j) {return i * clientsCount + j; };


		ivector reformulatedBudgets = budgets;
		for (int j = 0; j < clientsCount; ++j)
		{
			for (int i = 0; i < leaderFacilityCount; ++i)
			{
				if (budgets[j] - (transCostsLeader[i][j] + leaderPrices[i]) >= 0)
				{
					reformulatedBudgets[j] = std::min(reformulatedBudgets[j], transCostsLeader[i][j] + leaderPrices[i] - 1);
				}
			}
		}


		itable costs;
		costs.reserve(facilityCount);
		for (int i = 0; i < leaderFacilityCount; ++i)
		{
			costs.push_back(transCostsLeader[i]);
		}
		for (int i = 0; i < followerFacilityCount; ++i)
		{
			costs.push_back(transCostsFollower[i]);
		}
		ivector upperBounds;
		upperBounds.reserve(facilityCount);
		for (int i = 0; i < leaderFacilityCount; ++i)
		{
			upperBounds.push_back(101); // TODO
		}
		for (int i = 0; i < followerFacilityCount; ++i)
		{
			upperBounds.push_back(followerPricesUB[i]);
		}

		auto rowSol = SolveSingleLevelProblem(reformulatedBudgets, transCostsFollower, followerPricesUB, startSolution, std::nullopt);
		int targetIncome = std::get<0>(rowSol);

		SCIP* scip = nullptr;
		SCIP_CALL(SCIPcreate(&scip));
		SCIP_CALL(SCIPincludeDefaultPlugins(scip));
		SCIPsetMessagehdlrQuiet(scip, true);
		SCIP_CALL(SCIPcreateProbBasic(scip, "lowerCooperative"));
		SCIP_CALL(SCIPsetObjsense(scip, SCIP_OBJSENSE_MAXIMIZE));

		std::vector<SCIP_VAR*> z_ij(facilityCount * clientsCount, nullptr);
		for (int i = 0; i < leaderFacilityCount * clientsCount; ++i)
		{
			SCIP_CALL(SCIPcreateVarBasic(scip, &z_ij[i], "", 0.0, SCIPinfinity(scip), 1.0, SCIP_VARTYPE_INTEGER));
			SCIP_CALL(SCIPaddVar(scip, z_ij[i]));
		}
		for (int i = leaderFacilityCount * clientsCount; i < facilityCount * clientsCount; ++i)
		{
			SCIP_CALL(SCIPcreateVarBasic(scip, &z_ij[i], "", 0.0, SCIPinfinity(scip), 0.0, SCIP_VARTYPE_INTEGER));
			SCIP_CALL(SCIPaddVar(scip, z_ij[i]));
		}
		std::vector<SCIP_VAR*> x_ij(facilityCount * clientsCount, nullptr);
		for (auto& x : x_ij)
		{
			SCIP_CALL(SCIPcreateVarBasic(scip, &x, "", 0.0, 1.0, 0.0, SCIP_VARTYPE_BINARY));
			SCIP_CALL(SCIPaddVar(scip, x));
		}
		std::vector<SCIP_VAR*> p_i(followerFacilityCount, nullptr);
		for (auto& p : p_i)
		{
			SCIP_CALL(SCIPcreateVarBasic(scip, &p, "", 0.0, SCIPinfinity(scip), 0.0, SCIP_VARTYPE_INTEGER));
			SCIP_CALL(SCIPaddVar(scip, p));
		}

		SCIP_CONS* mainConstr;
		SCIP_CALL(SCIPcreateConsBasicLinear(scip, &mainConstr, "", 0, nullptr, nullptr, targetIncome, targetIncome));
		for (int i = leaderFacilityCount * clientsCount; i < facilityCount * clientsCount; ++i)
		{
			SCIP_CALL(SCIPaddCoefLinear(scip, mainConstr, z_ij[i], 1.0));
		}
		SCIP_CALL(SCIPaddCons(scip, mainConstr));

		std::vector<SCIP_CONS*> constr1(clientsCount, nullptr);
		for (int j = 0; j < clientsCount; ++j)
		{
			SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr1[j], "", 0, nullptr, nullptr, 0.0, SCIPinfinity(scip)));
			for (int i = 0; i < facilityCount; ++i)
			{
				SCIP_CALL(SCIPaddCoefLinear(scip, constr1[j], x_ij[toIdx(i, j)], budgets[j] - costs[i][j]));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr1[j], z_ij[toIdx(i, j)], -1.0));
			}
			SCIP_CALL(SCIPaddCons(scip, constr1[j]));
		}

		std::vector<SCIP_CONS*> constr2(clientsCount * facilityCount, nullptr);
		for (int j = 0; j < clientsCount; ++j)
		{
			for (int k = 0; k < leaderFacilityCount; ++k)
			{
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr2[toIdx(k, j)], "", 0, nullptr, nullptr, -costs[k][j] - leaderPrices[k], SCIPinfinity(scip)));
				for (int i = 0; i < facilityCount; ++i)
				{
					SCIP_CALL(SCIPaddCoefLinear(scip, constr2[toIdx(k, j)], x_ij[toIdx(i, j)], -costs[i][j]));
					SCIP_CALL(SCIPaddCoefLinear(scip, constr2[toIdx(k, j)], z_ij[toIdx(i, j)], -1.0));
				}
				SCIP_CALL(SCIPaddCons(scip, constr2[toIdx(k, j)]));
			}
			for (int k = leaderFacilityCount; k < facilityCount; ++k)
			{
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr2[toIdx(k, j)], "", 0, nullptr, nullptr, -costs[k][j], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr2[toIdx(k, j)], p_i[k - leaderFacilityCount], 1.0));
				for (int i = 0; i < facilityCount; ++i)
				{
					SCIP_CALL(SCIPaddCoefLinear(scip, constr2[toIdx(k, j)], x_ij[toIdx(i, j)], -costs[i][j]));
					SCIP_CALL(SCIPaddCoefLinear(scip, constr2[toIdx(k, j)], z_ij[toIdx(i, j)], -1.0));
				}
				SCIP_CALL(SCIPaddCons(scip, constr2[toIdx(k, j)]));
			}
		}

		std::vector<SCIP_CONS*> constr3(clientsCount * facilityCount, nullptr);
		std::vector<SCIP_CONS*> constr4(clientsCount * facilityCount, nullptr);
		for (int j = 0; j < clientsCount; ++j)
		{
			for (int i = 0; i < leaderFacilityCount; ++i)
			{
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr3[toIdx(i, j)], "", 0, nullptr, nullptr, -upperBounds[i] - leaderPrices[i], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr3[toIdx(i, j)], x_ij[toIdx(i, j)], -upperBounds[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr3[toIdx(i, j)], z_ij[toIdx(i, j)], -1.0));
				SCIP_CALL(SCIPaddCons(scip, constr3[toIdx(i, j)]));

				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr4[toIdx(i, j)], "", 0, nullptr, nullptr, -upperBounds[i] + leaderPrices[i], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr4[toIdx(i, j)], x_ij[toIdx(i, j)], -upperBounds[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr4[toIdx(i, j)], z_ij[toIdx(i, j)], 1.0));
				SCIP_CALL(SCIPaddCons(scip, constr4[toIdx(i, j)]));
			}


			for (int i = leaderFacilityCount; i < facilityCount; ++i)
			{
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr3[toIdx(i, j)], "", 0, nullptr, nullptr, -upperBounds[i], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr3[toIdx(i, j)], p_i[i - leaderFacilityCount], 1.0));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr3[toIdx(i, j)], x_ij[toIdx(i, j)], -upperBounds[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr3[toIdx(i, j)], z_ij[toIdx(i, j)], -1.0));
				SCIP_CALL(SCIPaddCons(scip, constr3[toIdx(i, j)]));

				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr4[toIdx(i, j)], "", 0, nullptr, nullptr, -upperBounds[i], SCIPinfinity(scip)));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr4[toIdx(i, j)], p_i[i - leaderFacilityCount], -1.0));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr4[toIdx(i, j)], x_ij[toIdx(i, j)], -upperBounds[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr4[toIdx(i, j)], z_ij[toIdx(i, j)], 1.0));
				SCIP_CALL(SCIPaddCons(scip, constr4[toIdx(i, j)]));
			}
		}

		std::vector<SCIP_CONS*> constr5(clientsCount * facilityCount, nullptr);
		for (int j = 0; j < clientsCount; ++j)
		{
			for (int i = 0; i < facilityCount; ++i)
			{
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr5[toIdx(i, j)], "", 0, nullptr, nullptr, -SCIPinfinity(scip), 0.0));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr5[toIdx(i, j)], x_ij[toIdx(i, j)], -upperBounds[i]));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr5[toIdx(i, j)], z_ij[toIdx(i, j)], 1.0));
				SCIP_CALL(SCIPaddCons(scip, constr5[toIdx(i, j)]));
			}
		}

		std::vector<SCIP_CONS*> constr6(clientsCount, nullptr);
		for (int j = 0; j < clientsCount; ++j)
		{
			SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr6[j], "", 0, nullptr, nullptr, -SCIPinfinity(scip), 1.0));
			for (int i = 0; i < facilityCount; ++i)
			{
				SCIP_CALL(SCIPaddCoefLinear(scip, constr6[j], x_ij[toIdx(i, j)], 1.0));
			}
			SCIP_CALL(SCIPaddCons(scip, constr6[j]));
		}

		ivector leaderBestOffer(clientsCount, std::numeric_limits<int>::max());
		for (int j = 0; j < clientsCount; ++j)
		{
			for (int i = 0; i < leaderFacilityCount; ++i)
			{
				if (budgets[j] - transCostsLeader[i][j] - leaderPrices[i] >= 0)
				{
					leaderBestOffer[j] = std::min(leaderBestOffer[j], transCostsLeader[i][j] + leaderPrices[i]);
				}
			}
		}

		std::vector<SCIP_CONS*> constr7;
		for (int j = 0; j < clientsCount; ++j)
		{
			if (leaderBestOffer[j] == std::numeric_limits<int>::max())
			{
				continue;
			}
			for (int i = leaderFacilityCount; i < facilityCount; ++i)
			{
				SCIP_CONS* constr = nullptr;
				SCIP_CALL(SCIPcreateConsBasicLinear(scip, &constr, "", 0, nullptr, nullptr, -SCIPinfinity(scip), std::max(0, leaderBestOffer[j] - costs[i][j] - 1)));
				SCIP_CALL(SCIPaddCoefLinear(scip, constr, z_ij[toIdx(i, j)], 1.0));
				SCIP_CALL(SCIPaddCons(scip, constr));
				constr7.push_back(constr);
			}
		}

		SCIP_SOL* initSol = nullptr;
		SCIP_CALL(SCIPcreateSol(scip, &initSol, nullptr));
		auto& followerStartPrices = std::get<1>(rowSol);
		auto [_, __, client—hoice, clientFacility] = SolveClientProblem(leaderPrices, followerStartPrices, budgets, transCostsLeader, transCostsFollower);
		for (int i = 0; i < leaderFacilityCount; ++i)
		{
			for (int j = 0; j < clientsCount; ++j)
			{
				if (client—hoice[j] == -1 && clientFacility[j] == i)
				{
					SCIP_CALL(SCIPsetSolVal(scip, initSol, z_ij[toIdx(i, j)], leaderPrices[i]));
					SCIP_CALL(SCIPsetSolVal(scip, initSol, x_ij[toIdx(i, j)], 1));
				}
				else
				{
					SCIP_CALL(SCIPsetSolVal(scip, initSol, z_ij[toIdx(i, j)], 0));
					SCIP_CALL(SCIPsetSolVal(scip, initSol, x_ij[toIdx(i, j)], 0));
				}
			}
		}
		for (int i = leaderFacilityCount; i < facilityCount; ++i)
		{
			for (int j = 0; j < clientsCount; ++j)
			{
				if (client—hoice[j] == 1 && clientFacility[j] == (i - leaderFacilityCount))
				{
					SCIP_CALL(SCIPsetSolVal(scip, initSol, z_ij[toIdx(i, j)], followerStartPrices[i - leaderFacilityCount]));
					SCIP_CALL(SCIPsetSolVal(scip, initSol, x_ij[toIdx(i, j)], 1));
				}
				else
				{
					SCIP_CALL(SCIPsetSolVal(scip, initSol, z_ij[toIdx(i, j)], 0));
					SCIP_CALL(SCIPsetSolVal(scip, initSol, x_ij[toIdx(i, j)], 0));
				}
			}
		}
		for (int k = 0; k < p_i.size(); ++k)
		{
			SCIP_CALL(SCIPsetSolVal(scip, initSol, p_i[k], followerStartPrices[k]));
		}

		//SCIP_Bool feasible;
		//SCIP_CALL(SCIPcheckSol(scip, initSol, TRUE, TRUE, TRUE, TRUE, TRUE, &feasible));
		//std::cout << feasible << std::endl;
		//assert(feasible);

		SCIP_Bool stored = false;
		SCIP_CALL(SCIPaddSolFree(scip, &initSol, &stored));
		assert(stored);

		SCIP_CALL(SCIPsolve(scip));
		SCIP_SOL* sol = nullptr;
		sol = SCIPgetBestSol(scip);

		assert(sol != nullptr);

		//puck data
		int leaderIncome = std::lround(SCIPgetSolOrigObj(scip, sol));
		int followerIncome = targetIncome;
		ivector followerPrices(followerFacilityCount);
		for (int i = 0; i < followerFacilityCount; ++i)
		{
			followerPrices[i] = std::lround(SCIPgetSolVal(scip, sol, p_i[i]));
		}
		output = std::tuple(leaderIncome, followerIncome, followerPrices);
		//SCIP_CALL(SCIPsetRealParam(scip, "limits/time", 3600))

		SCIP_CALL(SCIPreleaseCons(scip, &mainConstr));
		for (auto& l : constr1)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : constr2)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : constr3)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : constr4)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : constr5)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : constr6)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : constr7)
		{
			SCIP_CALL(SCIPreleaseCons(scip, &l));
		}
		for (auto& l : z_ij)
		{
			SCIP_CALL(SCIPreleaseVar(scip, &l));
		}
		for (auto& l : x_ij)
		{
			SCIP_CALL(SCIPreleaseVar(scip, &l));
		}
		for (auto& l : p_i)
		{
			SCIP_CALL(SCIPreleaseVar(scip, &l));
		}
		SCIP_CALL(SCIPfree(&scip));

		return SCIP_OKAY;
	}


std::tuple<int, int, ivector> SolveCooperativeProblem(const ivector& leaderPrices , const ivector& budgets, const itable& transCostsLeader, const itable& transCostsFollower, 
	const ivector& followerPricesUB, const std::optional<ivector>& startSolution)
{
	std::tuple<int, int, ivector> output;
	SolveCooperativeProblemInternal(leaderPrices, budgets, transCostsLeader, transCostsFollower, followerPricesUB, startSolution, output);
	return output;
}



}
