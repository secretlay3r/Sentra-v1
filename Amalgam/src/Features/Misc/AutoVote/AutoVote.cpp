#include "AutoVote.h"

#include "../../Players/PlayerUtils.h"

void CAutoVote::UserMessage(bf_read& msgData)
{
	 msgData.ReadByte();
	const int iVoteID = msgData.ReadLong();
	 msgData.ReadByte();
	char sReason[256]; msgData.ReadString(sReason, sizeof(sReason));
	char sTarget[256]; msgData.ReadString(sTarget, sizeof(sTarget));
	const int iTarget = msgData.ReadByte() >> 1;
	msgData.Seek(0);


	bool bProtectFromKick = F::PlayerUtils.IsIgnored(iTarget);


	if (!Vars::Misc::Automation::AutoF2IgnoreFriends.Value)
	{
		if (H::Entities.IsFriend(iTarget) || H::Entities.InParty(iTarget))
			bProtectFromKick = true;
	}

	if (Vars::Misc::Automation::AutoF2Ignored.Value && bProtectFromKick)
	{
		I::ClientState->SendStringCmd(std::format("vote {} option2", iVoteID).c_str());
	}
	else if (Vars::Misc::Automation::AutoF1Priority.Value && F::PlayerUtils.IsPrioritized(iTarget)
		&& !H::Entities.IsFriend(iTarget)
		&& !H::Entities.InParty(iTarget))
	{
		I::ClientState->SendStringCmd(std::format("vote {} option1", iVoteID).c_str());
	}
}