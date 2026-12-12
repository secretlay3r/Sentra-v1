#include "../SDK/SDK.h"

#include "../Features/Players/PlayerUtils.h"

MAKE_SIGNATURE(GetPlayerNameForSteamID_GetFriendPersonaName_Call, "client.dll", "41 B9 ? ? ? ? 44 8B C3 48 8B C8", 0x0);

MAKE_HOOK(ISteamFriends_GetFriendPersonaName, U::Memory.GetVirtual(I::SteamFriends, 7), const char*,
	void* rcx, CSteamID steamIDFriend)
{
#ifdef DEBUG_HOOKS
	if (!Vars::Hooks::ISteamFriends_GetFriendPersonaName[DEFAULT_BIND])
		return CALL_ORIGINAL(rcx, steamIDFriend);
#endif

	const auto dwDesired = S::GetPlayerNameForSteamID_GetFriendPersonaName_Call();
	const auto dwRetAddr = uintptr_t(_ReturnAddress());

	if (dwRetAddr == dwDesired && Vars::Visuals::UI::StreamerMode.Value)
	{
		// Find player index from account ID to use the full GetNameType with Privacy check
		const uint32_t uAccountID = steamIDFriend.GetAccountID();
		int iIndex = 0;
		if (auto pResource = H::Entities.GetResource())
		{
			for (int n = 1; n <= I::EngineClient->GetMaxClients(); n++)
			{
				if (pResource->m_bValid(n) && pResource->m_iAccountID(n) == uAccountID)
				{
					iIndex = n;
					break;
				}
			}
		}

		const int iType = iIndex ? F::PlayerUtils.GetNameType(iIndex) : F::PlayerUtils.GetNameType(uAccountID);
		if (iType & NameTypeEnum::Privacy)
		{
			switch (iType & ~NameTypeEnum::Privacy)
			{
			case NameTypeEnum::Local: return "Local";
			case NameTypeEnum::Friend: return "Friend";
			case NameTypeEnum::Party: return "Party";
			case NameTypeEnum::Player: return "Player";
			}
		}
	}

	return CALL_ORIGINAL(rcx, steamIDFriend);
}