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

#include "Preferences.h"
#include "FileSystem.h"
#include "Logger.h"
#include "boost/property_tree/ptree.hpp"
#include "boost/property_tree/ini_parser.hpp"
#include "cIGZCOM.h"

namespace
{
	void ReadWeightsFromSection(const boost::property_tree::ptree& tree, Preferences::NetworkWeighting& weighting)
	{
		weighting.streetWeight = tree.get<float>("StreetConnectionWeight");
		weighting.roadAndOneWayRoadWeight = tree.get<float>("RoadAndOneWayRoadConnectionWeight");
		weighting.avenueWeight = tree.get<float>("AvenueConnectionWeight");
		weighting.railWeight = tree.get<float>("RailConnectionWeight");
	}
}

Preferences::Preferences()
	: residentialNetworkWeighting(0.0f, 1.0f, 2.0f, 10.0f),
	  commercialNetworkWeighting(0.0f, -2.0f, -5.0f, 0.0f),
	  industrialNetworkWeighting(0.0f, -1.0f, -1.0f, -5.0f)
{
}

void Preferences::Load(cIGZCOM* const pCOM)
{
	LoadPreferencesFromDllConfigFile();
}

const Preferences::NetworkWeighting& Preferences::GetWeightingForTargetZone(cISC4GrowthDeveloper::TargetZoneType type) const
{
	static const NetworkWeighting sInvalid(0.0f, 0.0f, 0.0f, 0.0f);

	switch (type)
	{
	case cISC4GrowthDeveloper::TargetZoneType::Residential:
		return residentialNetworkWeighting;
	case cISC4GrowthDeveloper::TargetZoneType::Commercial:
		return commercialNetworkWeighting;
	case cISC4GrowthDeveloper::TargetZoneType::Industrial:
		return industrialNetworkWeighting;
	default:
		return sInvalid;
	}
}

void Preferences::LoadPreferencesFromDllConfigFile()
{
	Logger& logger = Logger::GetInstance();

	try
	{
		std::filesystem::path path = FileSystem::GetConfigFilePath();

		std::ifstream stream(path, std::ifstream::in);

		if (stream)
		{
			boost::property_tree::ptree tree;

			boost::property_tree::ini_parser::read_ini(stream, tree);

			auto residentialSection = tree.get_child_optional("ResidentialZones");

			if (residentialSection)
			{
				ReadWeightsFromSection(residentialSection.value(), residentialNetworkWeighting);
			}

			auto commercialSection = tree.get_child_optional("CommercialZones");

			if (commercialSection)
			{
				ReadWeightsFromSection(commercialSection.value(), commercialNetworkWeighting);
			}

			auto industrialSection = tree.get_child_optional("IndustrialZones");

			if (industrialSection)
			{
				ReadWeightsFromSection(industrialSection.value(), industrialNetworkWeighting);
			}
		}
		else
		{
			logger.WriteLine(LogLevel::Error, "Failed to open the DLL INI file.");
		}
	}
	catch (const std::exception& e)
	{
		logger.WriteLineFormatted(
			LogLevel::Error,
			"Error reading the DLL INI file: %s",
			e.what());
	}
}

