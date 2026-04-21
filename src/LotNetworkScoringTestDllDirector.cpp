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

#include "version.h"
#include "FileSystem.h"
#include "Logger.h"
#include "cSC4TractDeveloperHooks.h"
#include "cIGZApp.h"
#include "cIGZCOM.h"
#include "cIGZFrameWork.h"
#include "cIGZMessageServer2.h"
#include "cIGZMessageTarget.h"
#include "cIGZMessageTarget2.h"
#include "cIGZString.h"
#include "cIGZWin.h"
#include "cISC4AdvisorSystem.h"
#include "cISC4App.h"
#include "cISC4City.h"
#include "cISCLua.h"
#include "cRZMessage2COMDirector.h"
#include "cRZMessage2Standard.h"
#include "cRZBaseString.h"
#include "DebugUtil.h"
#include "GZServPtrs.h"
#include "Preferences.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

static constexpr uint32_t kLotNetworkScoringTestDirectorID = 0x967A0CF6;

class LotNetworkScoringTestDllDirector : public cRZMessage2COMDirector
{
public:
	LotNetworkScoringTestDllDirector()
	{
		std::filesystem::path logFilePath = FileSystem::GetLogFilePath();

		Logger& logger = Logger::GetInstance();
		logger.Init(logFilePath, LogLevel::Error);
		logger.WriteLogFileHeader("SC4LotNetworkScoringTest v" PLUGIN_VERSION_STR);
	}

	uint32_t GetDirectorID() const
	{
		return kLotNetworkScoringTestDirectorID;
	}

	bool DoMessage(cIGZMessage2* pMessage)
	{
		return true;
	}

	bool OnStart(cIGZCOM * pCOM)
	{
		preferences.Load(pCOM);

		cSC4TractDeveloperHooks::Install(&preferences);

		return true;
	}

	Preferences preferences;
};

cRZCOMDllDirector* RZGetCOMDllDirector() {
	static LotNetworkScoringTestDllDirector sDirector;
	return &sDirector;
}