/*
 * AMFP-2026: the brief "new hint / note" HUD rows (Enhanced option). A new hint or note shows
 * its D-pad shortcut for a few seconds, then fades; opening it hides the row. Pure logic,
 * unit tested in tests/cpp/test_journal_toast.cpp.
 */
#ifndef LUX_JOURNAL_TOAST_H
#define LUX_JOURNAL_TOAST_H

static const float kLuxToastTime = 6.0f;
static const float kLuxToastFadeIn = 0.3f;
static const float kLuxToastFadeOut = 1.0f;

class cLuxJournalToast
{
public:
	cLuxJournalToast() : mfHint(0), mfNote(0) {}

	void OnNewHint() { mfHint = kLuxToastTime; }
	void OnNewNote() { mfNote = kLuxToastTime; }
	void OnOpenedHint() { mfHint = 0; }
	void OnOpenedNote() { mfNote = 0; }
	void Clear() { mfHint = mfNote = 0; }

	void Update(float afTimeStep)
	{
		if(afTimeStep <= 0) return;
		mfHint = mfHint > afTimeStep ? mfHint - afTimeStep : 0;
		mfNote = mfNote > afTimeStep ? mfNote - afTimeStep : 0;
	}

	float HintAlpha() const { return Alpha(mfHint); }
	float NoteAlpha() const { return Alpha(mfNote); }

private:
	static float Alpha(float afLeft)
	{
		if(afLeft <= 0) return 0;
		float fShown = kLuxToastTime - afLeft;
		if(fShown < kLuxToastFadeIn) return fShown / kLuxToastFadeIn;
		if(afLeft < kLuxToastFadeOut) return afLeft / kLuxToastFadeOut;
		return 1;
	}

	float mfHint, mfNote;
};

#endif
