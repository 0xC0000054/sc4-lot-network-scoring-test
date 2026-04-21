/*
 * This file is part of sc4-lot-network-scoring-test, a DLL Plugin for SimCity 4
 * that experiments with modifying the game's growable RCI network connection scoring.
 *
 * Copyright (C) 2026 Nicholas Hayes
 *
 * sc4-lot-network-scoring-test is free software: you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * sc4-lot-network-scoring-test is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with sc4-lua-extensions.
 * If not, see <http://www.gnu.org/licenses/>.
 */

#include "cSC4TractDeveloperHooks.h"
#include "cISC4BuildingDevelopmentSimulator.h"
#include "cISC4GrowthDeveloper.h"
#include "cISC4Lot.h"
#include "GZServPtrs.h"
#include "Logger.h"
#include "Patcher.h"
#include "SC4Rect.h"
#include "SC4Vector.h"
#include "SC4VersionDetection.h"
#include "SCLuaUtil.h"
#include <cstddef>
#include <cstdint>

namespace
{
	struct cSC4TractDeveloper
	{
		struct CandidateLot
		{
			enum class DevelopmentType : uint32_t
			{
				TakeOverAbandoned = 1,
				LotSameSize = 2,
				LotAggregation = 3,
				LotSubdivision = 4,
			};

			DevelopmentType developmentType;					// 0x0
			cISC4Lot* pExistingLot;								// 0x4
			uint32_t lotLocationX;								// 0x8
			uint32_t lotLocationZ;								// 0xc
			uint32_t facing;									// 0x10
			uint8_t lotSizeX;									// 0x14
			uint8_t lotSizeZ;									// 0x15
			uint32_t lotSet[3];									// 0x18 - set<cISC4Lot*>
			int32_t totalNonVacantCapacity;						// 0x24
			int32_t totalVacantCapacity;						// 0x28
			uint32_t growthStage;								// 0x2c
			cISC4BuildingOccupant::WealthType wealth;			// 0x30
			float score;										// 0x34
			SC4Rect<int32_t> lotBounds;							// 0x38
			uint8_t unknown1[0x28];
			// The base game used the streetConnections vector to track
			// both streets and the unimplemented dirt road network.
			// Because NAM repurposed the dirt road network for its
			// Real Highway (RHW) network, we patch the game to not count
			// the dirt road connections.
			// See
			SC4Vector<uint32_t> streetConnections;				// 0x70
			SC4Vector<uint32_t> roadOrOneWayRoadConnections;	// 0x7c
			SC4Vector<uint32_t> avenueConnections;				// 0x88
			SC4Vector<uint32_t> railConnections;				// 0x94
			uint8_t field_0xa0;									// 0xa0
		};

		static_assert(sizeof(CandidateLot) == 0xa4);
		static_assert(offsetof(CandidateLot, pExistingLot) == 0x4);
		static_assert(offsetof(CandidateLot, lotSet) == 0x18);
		static_assert(offsetof(CandidateLot, lotBounds) == 0x38);
		static_assert(offsetof(CandidateLot, streetConnections) == 0x70);
		static_assert(offsetof(CandidateLot, field_0xa0) == 0xa0);

		void* vtable;												// 0x0
		void* messageTarget2;										// 0x4
		void* gzSerialzable;										// 0x8
		int initialized;											// 0xc
		int refCount;												// 0x10
		void* pMS2;													// 0x14
		void* pCity;												// 0x18
		cISC4BuildingDevelopmentSimulator* pBuildingDevelopmentSim; // 0x1c
		void* pLandValueSim;										// 0x20
		void* pLotConfigurationManager;								// 0x24
		void* pLotDeveloper;										// 0x28
		void* pLotManager;											// 0x2c
		void* pPlumbingSim;											// 0x30
		void* pPowerSim;											// 0x34
		void* pTrafficSim;											// 0x38
		void* pZoneManager;											// 0x3c
		// begin tunable values
		float overbuild;											// 0x40
		float reoccupyThresholds[2];								// 0x44
		float redevelopSizeThreshold;								// 0x4c
		float demolitionCosts[2];									// 0x50
		float newLotCosts[2];										// 0x58
		float occupancyVariation;									// 0x60
		float minVacancyRange[2];									// 0x64
		uint8_t kickOutLowerWealth;									// 0x6c
		uint8_t kickOutLowerWealthPadding[3];
		SC4Vector<uint32_t> availableStyles;						// 0x70
		int yearsBetweenStyles;										// 0x7c
		// end tunable values
		cISC4GrowthDeveloper* pCurrentDeveloper;					// 0x80
		uint8_t unknown1[0x94];										// 0x84 - 0x117
		SC4Vector<uint32_t> activeStyles;							// 0x118
		uint32_t currentStyleIndex;									// 0x124
		uint32_t yearsPassed;										// 0x128
		uint8_t changeStylesEveryNYears;							// 0x12c
	};

	static_assert(offsetof(cSC4TractDeveloper, initialized) == 0xc);
	static_assert(offsetof(cSC4TractDeveloper, pZoneManager) == 0x3c);
	static_assert(offsetof(cSC4TractDeveloper, kickOutLowerWealth) == 0x6c);
	static_assert(offsetof(cSC4TractDeveloper, yearsBetweenStyles) == 0x7c);
	static_assert(offsetof(cSC4TractDeveloper, activeStyles) == 0x118);
	static_assert(offsetof(cSC4TractDeveloper, currentStyleIndex) == 0x124);
	static_assert(offsetof(cSC4TractDeveloper, changeStylesEveryNYears) == 0x12c);

	static const Preferences* spPreferences = nullptr;

	float ScoreLotNetworkConnections(float networkWeighting, float initialScore, const SC4Vector<uint32_t>& connectionsPerSide)
	{
		float score = initialScore;

		for (size_t i = 0; i < 4; i++)
		{
			const float weighting = static_cast<float>(connectionsPerSide[i]) * networkWeighting;

			score += weighting;
		}

		return score;
	}

	void PerformCandidateLotNetworkWeighting(cSC4TractDeveloper* pThis, cSC4TractDeveloper::CandidateLot* pCandidateLot)
	{
		const cISC4GrowthDeveloper::TargetZoneType targetZone = pThis->pCurrentDeveloper->GetType();

		const Preferences::NetworkWeighting& weighting = spPreferences->GetWeightingForTargetZone(targetZone);

		if (weighting.streetWeight != 0.0f)
		{
			pCandidateLot->score = ScoreLotNetworkConnections(
				weighting.streetWeight,
				pCandidateLot->score,
				pCandidateLot->streetConnections);
		}

		if (weighting.roadAndOneWayRoadWeight != 0.0f)
		{
			pCandidateLot->score = ScoreLotNetworkConnections(
				weighting.roadAndOneWayRoadWeight,
				pCandidateLot->score,
				pCandidateLot->roadOrOneWayRoadConnections);
		}

		if (weighting.avenueWeight != 0.0f)
		{
			pCandidateLot->score = ScoreLotNetworkConnections(
				weighting.avenueWeight,
				pCandidateLot->score,
				pCandidateLot->avenueConnections);
		}

		if (weighting.railWeight != 0.0f)
		{
			pCandidateLot->score = ScoreLotNetworkConnections(
				weighting.railWeight,
				pCandidateLot->score,
				pCandidateLot->railConnections);
		}
	}

	static const uintptr_t ScoreCandidateLots_NetworkWeighting_Continue = 0x705901;

	void NAKED_FUN Hooked_ScoreCandidateLots_NetworkWeighting()
	{
		__asm
		{
			push eax // preserve registers
			push ecx
			push edx
			push esi // candidate lot pointer
			push edi // this pointer
			call PerformCandidateLotNetworkWeighting // (cdecl)
			add esp, 8
			pop edx // restore registers
			pop ecx
			pop eax
			jmp ScoreCandidateLots_NetworkWeighting_Continue
		}
	}
}

bool cSC4TractDeveloperHooks::Install(const Preferences* pPreferences)
{
	bool result = false;

	Logger& logger = Logger::GetInstance();

	if (pPreferences)
	{
		const uint16_t gameVersion = SC4VersionDetection::GetGameVersion();

		if (gameVersion == 641)
		{
			constexpr uintptr_t ScoreCandidateLots_Inject = 0x705863;
			constexpr uintptr_t FindNetworks_Inject = 0x7050e0;
			constexpr uintptr_t FindNetworks_Continue = 0x7050f2;

			try
			{
				Patcher::InstallJump(
					ScoreCandidateLots_Inject,
					reinterpret_cast<uintptr_t>(&Hooked_ScoreCandidateLots_NetworkWeighting));

				// The base game used the CandidateLot streetConnections vector to track
				// both streets and the unimplemented dirt road network.
				// Because NAM repurposed the dirt road network for its Real Highway (RHW)
				// network, we patch the game to not count the dirt road connections.
				Patcher::InstallJump(FindNetworks_Inject, FindNetworks_Continue);
				spPreferences = pPreferences;

				logger.WriteLine(LogLevel::Info, "Installed the cGZLuaScriptServer hooks.");
				result = true;
			}
			catch (const std::exception& e)
			{
				logger.WriteLineFormatted(
					LogLevel::Error,
					"Failed to install the cGZLuaScriptServer hooks: %s",
					e.what());
			}
		}
		else
		{
			logger.WriteLineFormatted(
				LogLevel::Error,
				"Failed to install the cGZLuaScriptServer hooks, unsupported game version: %d",
				gameVersion);
		}
	}

	return result;
}