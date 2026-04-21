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

#pragma once

#include "cISC4GrowthDeveloper.h"

class cIGZCOM;

class Preferences final
{
public:
	struct NetworkWeighting
	{
		float streetWeight;
		float roadAndOneWayRoadWeight;
		float avenueWeight;
		float railWeight;

		NetworkWeighting(float street, float roadAndOneWayRoad, float avenue, float rail)
			: streetWeight(street),
			  roadAndOneWayRoadWeight(roadAndOneWayRoad),
			  avenueWeight(avenue),
			  railWeight(rail)
		{
		}
	};


	Preferences();

	void Load(cIGZCOM* const pCOM);

	const NetworkWeighting& GetWeightingForTargetZone(cISC4GrowthDeveloper::TargetZoneType type) const;

private:
	void LoadPreferencesFromDllConfigFile();

	NetworkWeighting residentialNetworkWeighting;
	NetworkWeighting commercialNetworkWeighting;
	NetworkWeighting industrialNetworkWeighting;
};

