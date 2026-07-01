//
// Scala microtuning scale loader
//

#ifndef _scalafileloader_h
#define _scalafileloader_h

#include <stdint.h>
#include <string>

class CScalaFileLoader
{
public:
	static const unsigned MaxScaleID = 99;
	static const unsigned MaxScaleEntries = 128;
	static const unsigned MIDINoteCount = 128;

	CScalaFileLoader (void);

	void Load (void);

	bool IsValidScale (unsigned nScaleID) const;
	unsigned GetNextScale (unsigned nScaleID, bool bUp) const;
	const int32_t *GetTuningTable (unsigned nScaleID) const;
	std::string GetDescription (unsigned nScaleID) const;
	unsigned GetEntryCount (unsigned nScaleID) const;
	int32_t GetPeriod (unsigned nScaleID) const;

	unsigned LoadSelectedID (void) const;
	bool SaveSelectedID (unsigned nScaleID) const;

private:
	struct TScale
	{
		bool Valid;
		unsigned EntryCount;
		int32_t Period;
		std::string Description;
		int32_t TuningOffsets[MIDINoteCount];
	};

	bool LoadScaleFile (const char *pFileName, unsigned nScaleID);
	bool ParseScaleText (const std::string &Text, TScale *pScale) const;
	bool BuildTuningTable (const int32_t *pEntries, unsigned nEntryCount,
			       int32_t nPeriod, int32_t *pOffsets) const;
	int ParseScaleID (const char *pFileName) const;

	static bool ReadTextFile (const char *pPath, std::string *pText);

private:
	TScale m_Scales[MaxScaleID+1];
};

#endif
