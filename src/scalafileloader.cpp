//
// Scala microtuning scale loader
//

#include "scalafileloader.h"
#include <fatfs/ff.h>
#include <circle/logger.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <vector>

LOGMODULE ("scalafile");

static const char ScaleDir[] = "SD:/scales";
static const char ConfigPath[] = "SD:/M0SS_config.txt";
static const char ConfigTempPath[] = "SD:/M0SS_config.tmp";
static const char ScaleProperty[] = "MTSScale";
static const int64_t Q24Octave = 1LL << 24;
static const int64_t Q24Semitone = Q24Octave / 12;

static std::string Trim (const std::string &Value)
{
	size_t Begin = 0;
	while (Begin < Value.length () && isspace ((unsigned char) Value[Begin]))
	{
		Begin++;
	}

	size_t End = Value.length ();
	while (End > Begin && isspace ((unsigned char) Value[End-1]))
	{
		End--;
	}

	return Value.substr (Begin, End-Begin);
}

static std::string FirstToken (const std::string &Value)
{
	size_t End = 0;
	while (End < Value.length () && !isspace ((unsigned char) Value[End]))
	{
		End++;
	}
	return Value.substr (0, End);
}

static int FloorDiv (int Value, int Divisor)
{
	int Quotient = Value / Divisor;
	int Remainder = Value % Divisor;
	if (Remainder < 0)
	{
		Quotient--;
	}
	return Quotient;
}

static int FloorMod (int Value, int Divisor)
{
	int Remainder = Value % Divisor;
	return Remainder < 0 ? Remainder + Divisor : Remainder;
}

CScalaFileLoader::CScalaFileLoader (void)
{
	for (unsigned i = 0; i <= MaxScaleID; i++)
	{
		m_Scales[i].Valid = false;
		m_Scales[i].EntryCount = 0;
		m_Scales[i].Period = 0;
		memset (m_Scales[i].TuningOffsets, 0, sizeof m_Scales[i].TuningOffsets);
	}

	// ID 00 is the built-in equal-tempered bypass.
	m_Scales[0].Valid = true;
	m_Scales[0].EntryCount = 12;
	m_Scales[0].Period = Q24Octave;
	m_Scales[0].Description = "12-TET";
}

void CScalaFileLoader::Load (void)
{
	for (unsigned i = 1; i <= MaxScaleID; i++)
	{
		m_Scales[i].Valid = false;
		m_Scales[i].EntryCount = 0;
		m_Scales[i].Period = 0;
		m_Scales[i].Description.clear ();
		memset (m_Scales[i].TuningOffsets, 0, sizeof m_Scales[i].TuningOffsets);
	}

	DIR Dir;
	FRESULT Result = f_opendir (&Dir, ScaleDir);
	if (Result == FR_OK)
	{
		f_closedir (&Dir);
	}
	else if (Result == FR_NO_PATH)
	{
		Result = f_mkdir (ScaleDir);
		if (Result != FR_OK)
		{
			LOGWARN ("Cannot create scale directory %s (err=%d)", ScaleDir, (int) Result);
			return;
		}
		LOGNOTE ("Created Scala scale directory %s", ScaleDir);
	}
	else
	{
		LOGWARN ("Cannot access scale directory %s (err=%d)", ScaleDir, (int) Result);
		return;
	}

	FIL ConfigFile;
	Result = f_open (&ConfigFile, ConfigPath, FA_READ);
	if (Result == FR_OK)
	{
		f_close (&ConfigFile);
	}
	else if (Result == FR_NO_FILE)
	{
		static const char DefaultConfig[] = "MTSScale=00\n";
		Result = f_open (&ConfigFile, ConfigPath, FA_WRITE | FA_CREATE_ALWAYS);
		if (Result == FR_OK)
		{
			UINT Written = 0;
			Result = f_write (&ConfigFile, DefaultConfig,
					  sizeof DefaultConfig-1, &Written);
			f_close (&ConfigFile);
			if (Result != FR_OK || Written != sizeof DefaultConfig-1)
			{
				LOGWARN ("Cannot initialize %s", ConfigPath);
			}
			else
			{
				LOGNOTE ("Created %s with default microtuning scale 00", ConfigPath);
			}
		}
		else
		{
			LOGWARN ("Cannot create %s (err=%d)", ConfigPath, (int) Result);
		}
	}
	else
	{
		LOGWARN ("Cannot access %s (err=%d)", ConfigPath, (int) Result);
	}

	FILINFO FileInfo;
	Result = f_findfirst (&Dir, &FileInfo, ScaleDir, "*");
	if (Result != FR_OK)
	{
		LOGWARN ("Cannot open scale directory %s (err=%d)", ScaleDir, (int) Result);
		return;
	}

	unsigned nLoaded = 0;
	while (Result == FR_OK && FileInfo.fname[0])
	{
		if ((FileInfo.fattrib & AM_DIR) == 0)
		{
			int nScaleID = ParseScaleID (FileInfo.fname);
			if (nScaleID > 0)
			{
				if (m_Scales[nScaleID].Valid)
				{
					LOGWARN ("Duplicate Scala scale ID %02d in %s", nScaleID, FileInfo.fname);
				}
				else if (LoadScaleFile (FileInfo.fname, (unsigned) nScaleID))
				{
					nLoaded++;
				}
			}
		}
		Result = f_findnext (&Dir, &FileInfo);
	}
	f_closedir (&Dir);

	LOGNOTE ("Loaded %u Scala scales", nLoaded);
}

bool CScalaFileLoader::IsValidScale (unsigned nScaleID) const
{
	return nScaleID <= MaxScaleID && m_Scales[nScaleID].Valid;
}

unsigned CScalaFileLoader::GetNextScale (unsigned nScaleID, bool bUp) const
{
	if (bUp)
	{
		for (unsigned i = nScaleID+1; i <= MaxScaleID; i++)
		{
			if (m_Scales[i].Valid)
			{
				return i;
			}
		}
	}
	else
	{
		for (int i = (int) nScaleID-1; i >= 0; i--)
		{
			if (m_Scales[i].Valid)
			{
				return (unsigned) i;
			}
		}
	}

	return nScaleID;
}

const int32_t *CScalaFileLoader::GetTuningTable (unsigned nScaleID) const
{
	return IsValidScale (nScaleID) ? m_Scales[nScaleID].TuningOffsets : nullptr;
}

std::string CScalaFileLoader::GetDescription (unsigned nScaleID) const
{
	return IsValidScale (nScaleID) ? m_Scales[nScaleID].Description : "";
}

unsigned CScalaFileLoader::GetEntryCount (unsigned nScaleID) const
{
	return IsValidScale (nScaleID) ? m_Scales[nScaleID].EntryCount : 0;
}

int32_t CScalaFileLoader::GetPeriod (unsigned nScaleID) const
{
	return IsValidScale (nScaleID) ? m_Scales[nScaleID].Period : 0;
}

bool CScalaFileLoader::LoadScaleFile (const char *pFileName, unsigned nScaleID)
{
	std::string Path = std::string (ScaleDir) + "/" + pFileName;
	std::string Text;
	if (!ReadTextFile (Path.c_str (), &Text))
	{
		LOGWARN ("Cannot read Scala scale %s", Path.c_str ());
		return false;
	}

	TScale Scale;
	Scale.Valid = false;
	Scale.EntryCount = 0;
	Scale.Period = 0;
	memset (Scale.TuningOffsets, 0, sizeof Scale.TuningOffsets);
	if (!ParseScaleText (Text, &Scale))
	{
		LOGWARN ("Invalid Scala scale %s", Path.c_str ());
		return false;
	}

	Scale.Valid = true;
	m_Scales[nScaleID] = Scale;
	LOGNOTE ("Scale %02u: %s (%u entries)", nScaleID,
		 Scale.Description.c_str (), Scale.EntryCount);
	return true;
}

bool CScalaFileLoader::ParseScaleText (const std::string &Text, TScale *pScale) const
{
	std::vector<std::string> Lines;
	size_t Position = 0;
	while (Position <= Text.length ())
	{
		size_t End = Text.find ('\n', Position);
		if (End == std::string::npos)
		{
			End = Text.length ();
		}

		std::string Line = Text.substr (Position, End-Position);
		size_t Comment = Line.find ('!');
		if (Comment != std::string::npos)
		{
			Line.erase (Comment);
		}
		Line = Trim (Line);
		if (!Line.empty ())
		{
			Lines.push_back (Line);
		}

		if (End == Text.length ())
		{
			break;
		}
		Position = End+1;
	}

	if (Lines.size () < 3)
	{
		return false;
	}

	pScale->Description = Lines[0];

	char *pEnd = nullptr;
	const std::string CountToken = FirstToken (Lines[1]);
	long Count = strtol (CountToken.c_str (), &pEnd, 10);
	if (pEnd == CountToken.c_str () || *pEnd != '\0'
	    || Count < 1 || Count > (long) MaxScaleEntries
	    || Lines.size () < (size_t) Count+2)
	{
		return false;
	}

	int32_t Entries[MaxScaleEntries];
	for (long i = 0; i < Count; i++)
	{
		const std::string Token = FirstToken (Lines[i+2]);
		double Octaves = 0.0;
		size_t Slash = Token.find ('/');
		if (Slash != std::string::npos)
		{
			const std::string NumeratorText = Token.substr (0, Slash);
			const std::string DenominatorText = Token.substr (Slash+1);
			char *pNumeratorEnd = nullptr;
			char *pDenominatorEnd = nullptr;
			double Numerator = strtod (NumeratorText.c_str (), &pNumeratorEnd);
			double Denominator = strtod (DenominatorText.c_str (), &pDenominatorEnd);
			if (pNumeratorEnd == NumeratorText.c_str () || *pNumeratorEnd != '\0'
			    || pDenominatorEnd == DenominatorText.c_str () || *pDenominatorEnd != '\0'
			    || !isfinite (Numerator) || !isfinite (Denominator)
			    || Numerator <= 0.0 || Denominator <= 0.0)
			{
				return false;
			}
			Octaves = log (Numerator / Denominator) / log (2.0);
		}
		else if (Token.find ('.') != std::string::npos)
		{
			char *pValueEnd = nullptr;
			double Cents = strtod (Token.c_str (), &pValueEnd);
			if (pValueEnd == Token.c_str () || *pValueEnd != '\0' || !isfinite (Cents))
			{
				return false;
			}
			Octaves = Cents / 1200.0;
		}
		else
		{
			char *pValueEnd = nullptr;
			double Ratio = strtod (Token.c_str (), &pValueEnd);
			if (pValueEnd == Token.c_str () || *pValueEnd != '\0'
			    || !isfinite (Ratio) || Ratio <= 0.0)
			{
				return false;
			}
			Octaves = log (Ratio) / log (2.0);
		}

		double Q24Value = Octaves * (double) Q24Octave;
		if (!isfinite (Q24Value) || Q24Value < (double) INT32_MIN
		    || Q24Value > (double) INT32_MAX)
		{
			return false;
		}
		Entries[i] = (int32_t) llround (Q24Value);
	}

	const int32_t Period = Entries[Count-1];
	if (Period <= 0
	    || !BuildTuningTable (Entries, (unsigned) Count, Period,
				  pScale->TuningOffsets))
	{
		return false;
	}

	pScale->EntryCount = (unsigned) Count;
	pScale->Period = Period;
	return true;
}

bool CScalaFileLoader::BuildTuningTable (const int32_t *pEntries,
					 unsigned nEntryCount,
					 int32_t nPeriod,
					 int32_t *pOffsets) const
{
	for (unsigned Note = 0; Note < MIDINoteCount; Note++)
	{
		const int RelativeKey = (int) Note-60;
		const int Cycle = FloorDiv (RelativeKey, (int) nEntryCount);
		const int Degree = FloorMod (RelativeKey, (int) nEntryCount);
		const int64_t DegreePitch = Degree == 0 ? 0 : pEntries[Degree-1];
		const int64_t ScalaPitch = (int64_t) Cycle*nPeriod + DegreePitch;
		const int64_t ETPitch = (int64_t) RelativeKey*Q24Semitone;
		const int64_t Offset = ScalaPitch-ETPitch;
		if (Offset < INT32_MIN || Offset > INT32_MAX)
		{
			return false;
		}
		pOffsets[Note] = (int32_t) Offset;
	}
	return true;
}

int CScalaFileLoader::ParseScaleID (const char *pFileName) const
{
	if (pFileName == nullptr || !isdigit ((unsigned char) pFileName[0])
	    || !isdigit ((unsigned char) pFileName[1]))
	{
		return -1;
	}

	size_t Length = strlen (pFileName);
	if (Length < 6 || strcasecmp (&pFileName[Length-4], ".scl") != 0)
	{
		return -1;
	}

	int ScaleID = (pFileName[0]-'0')*10 + pFileName[1]-'0';
	return ScaleID >= 1 && ScaleID <= (int) MaxScaleID ? ScaleID : -1;
}

unsigned CScalaFileLoader::LoadSelectedID (void) const
{
	std::string Text;
	if (!ReadTextFile (ConfigPath, &Text))
	{
		return 0;
	}

	const std::string Prefix = std::string (ScaleProperty) + "=";
	size_t Position = 0;
	while (Position <= Text.length ())
	{
		size_t End = Text.find ('\n', Position);
		if (End == std::string::npos)
		{
			End = Text.length ();
		}
		std::string Line = Trim (Text.substr (Position, End-Position));
		if (Line.compare (0, Prefix.length (), Prefix) == 0)
		{
			const std::string Value = Trim (Line.substr (Prefix.length ()));
			char *pEnd = nullptr;
			long ScaleID = strtol (Value.c_str (), &pEnd, 10);
			if (pEnd != nullptr && *pEnd == '\0'
			    && ScaleID >= 0 && ScaleID <= (long) MaxScaleID
			    && IsValidScale ((unsigned) ScaleID))
			{
				return (unsigned) ScaleID;
			}
			return 0;
		}
		if (End == Text.length ())
		{
			break;
		}
		Position = End+1;
	}
	return 0;
}

bool CScalaFileLoader::SaveSelectedID (unsigned nScaleID) const
{
	if (!IsValidScale (nScaleID))
	{
		return false;
	}

	std::string Existing;
	ReadTextFile (ConfigPath, &Existing);

	const std::string Prefix = std::string (ScaleProperty) + "=";
	const std::string Setting = Prefix + std::to_string (nScaleID);
	std::string Output;
	bool Replaced = false;
	size_t Position = 0;
	while (Position < Existing.length ())
	{
		size_t End = Existing.find ('\n', Position);
		bool HasNewline = End != std::string::npos;
		if (!HasNewline)
		{
			End = Existing.length ();
		}
		std::string Line = Existing.substr (Position, End-Position);
		if (Trim (Line).compare (0, Prefix.length (), Prefix) == 0)
		{
			Output += Setting;
			Replaced = true;
		}
		else
		{
			Output += Line;
		}
		Output += "\n";
		Position = HasNewline ? End+1 : End;
	}
	if (!Replaced)
	{
		Output += Setting + "\n";
	}

	FIL File;
	FRESULT Result = f_open (&File, ConfigTempPath, FA_WRITE | FA_CREATE_ALWAYS);
	if (Result != FR_OK)
	{
		LOGWARN ("Cannot write %s (err=%d)", ConfigTempPath, (int) Result);
		return false;
	}

	UINT Written = 0;
	Result = f_write (&File, Output.c_str (), Output.length (), &Written);
	f_close (&File);
	if (Result != FR_OK || Written != Output.length ())
	{
		f_unlink (ConfigTempPath);
		LOGWARN ("Cannot save microtuning selection");
		return false;
	}

	f_unlink (ConfigPath);
	Result = f_rename (ConfigTempPath, ConfigPath);
	if (Result != FR_OK)
	{
		f_unlink (ConfigTempPath);
		LOGWARN ("Cannot replace %s (err=%d)", ConfigPath, (int) Result);
		return false;
	}
	return true;
}

bool CScalaFileLoader::ReadTextFile (const char *pPath, std::string *pText)
{
	pText->clear ();
	FIL File;
	FRESULT Result = f_open (&File, pPath, FA_READ);
	if (Result != FR_OK)
	{
		return false;
	}

	char Buffer[512];
	UINT Read = 0;
	do
	{
		Result = f_read (&File, Buffer, sizeof Buffer, &Read);
		if (Result == FR_OK && Read > 0)
		{
			pText->append (Buffer, Read);
		}
	} while (Result == FR_OK && Read > 0);
	f_close (&File);
	return Result == FR_OK;
}
