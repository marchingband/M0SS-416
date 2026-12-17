//
// perftimer.cpp
//
// MiniDexed - Dexed FM synthesizer for bare metal Raspberry Pi
// Copyright (C) 2022  The MiniDexed Team
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
#include "perftimer.h"
#include <iostream>

CPerformanceTimer::CPerformanceTimer (const char *pName, unsigned nDeadlineMicros)
:	m_Name (pName),
	m_nDeadlineMicros (nDeadlineMicros),
	m_nMaximumMicros (0),
	m_nDeadlineMisses (0),
	m_nLastDumpTicks (0)
{
}

void CPerformanceTimer::Start (void)
{
	m_nStartTicks = CTimer::GetClockTicks ();
}

void CPerformanceTimer::Stop (void)
{
	unsigned nEndTicks = CTimer::GetClockTicks ();
	unsigned nMicros = (nEndTicks - m_nStartTicks) / (CLOCKHZ / 1000000);

	// One writer (audio), one reader (UI/logger); no lock in the render path.
	if (nMicros > __atomic_load_n (&m_nMaximumMicros, __ATOMIC_RELAXED))
	{
		__atomic_store_n (&m_nMaximumMicros, nMicros, __ATOMIC_RELAXED);
	}
	if (m_nDeadlineMicros && nMicros > m_nDeadlineMicros)
	{
		unsigned nMisses = __atomic_load_n (&m_nDeadlineMisses, __ATOMIC_RELAXED);
		__atomic_store_n (&m_nDeadlineMisses, nMisses + 1, __ATOMIC_RELAXED);
	}
}

void CPerformanceTimer::Dump (unsigned nIntervalTicks)
{
	unsigned nTicks = CTimer::GetClockTicks ();

	if (nTicks - m_nLastDumpTicks >= nIntervalTicks)
	{
		m_nLastDumpTicks = nTicks;

		unsigned nMaximumMicros = __atomic_load_n (&m_nMaximumMicros, __ATOMIC_RELAXED);

		std::cout << m_Name << ": Maximum duration was " << nMaximumMicros <<  "us";

		if (m_nDeadlineMicros != 0)
		{
			std::cout << " (" << nMaximumMicros*100 / m_nDeadlineMicros << "%), over-budget blocks " << __atomic_load_n (&m_nDeadlineMisses, __ATOMIC_RELAXED);
		}

		std::cout << std::endl;
	}
}
