#include "cases.h"

/* Story and UI foundation only. Do not activate production content until the
   case analyst supplies validated records, reveal links and accepted arguments. */
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static const TleSuspect suspects[] = {
    {1, "Felix Ramos", "Stage manager"},
    {2, "Nico Dela Cruz", "Lead actor"},
    {3, "Bea Lim", "Props coordinator"}
};

/* Scripted dialogue is not yet mapped to evaluator claim IDs. */
static const TleDialogue interviews[] = {
    {1, "Did you enter backstage during the final scene?", "I did not enter backstage between 9:14 and 9:18 p.m."},
    {1, "What was your responsibility that night?", "I managed the stage cues and headset checks. The last scene was busy."},
    {1, "How did the final cue execute?", "Cue 41 was triggered manually. I was responsible for it."},
    {1, "Did you approve voucher 82?", "No. I did not approve production voucher 82."},
    {2, "Where were you at 9:17-9:20 p.m.?", "I was on stage throughout that interval. The recording should show it."},
    {2, "When did you leave the stage?", "After the performance ended at 9:22. I heard about Clara afterward."},
    {3, "Where were you during the incident?", "I was at the equipment desk throughout 9:17-9:20 p.m."},
    {3, "Who can confirm your handover?", "The equipment officer was with me the whole time. We signed the handover together."},
};

static const TleCaseStory story = {
    .hook = "A final cue. An unverified alibi. Three accounts.",
    .briefing = "At 9:25 p.m., Clara Mendoza was found unconscious backstage. The verified incident window is 9:17-9:20 p.m. Access checks exclude anyone other than the three people under investigation. Felix says he never entered backstage during the final scene. Begin with his account.",
    .objective = "Review Felix, Nico and Bea's accounts. Consider which records could establish their whereabouts.",
    .suspects = suspects, .suspect_count = COUNT(suspects),
    .interviews = interviews, .interview_count = COUNT(interviews)
};

const TleCaseInfo tle_final_bow = {
    .id = 2,
    .title = "The Final Bow",
    .focus = "Test an alibi against timed observations.",
    .status = "Story preview - analysis pending",
    .content = NULL,
    .story = &story
};
