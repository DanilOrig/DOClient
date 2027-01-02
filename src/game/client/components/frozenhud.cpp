#include "frozenhud.h"

#include <base/str.h>

#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/animstate.h>
#include <game/client/components/scoreboard.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>

#include <algorithm>
#include <vector>

void CFrozenHud::OnRender()
{
	if(g_Config.m_EcFrozenTeesText <= 0 && g_Config.m_EcFrozenTeesHud <= 0 && !g_Config.m_EcLastNotify)
		return;

	if(!GameClient()->m_GameInfo.m_EntitiesDDRace)
		return;

	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	const CScreenRect ScreenRect = Graphics()->GetScreen();
	const float ScreenW = ScreenRect.m_BottomRight.x - ScreenRect.m_TopLeft.x;
	const float ScreenH = ScreenRect.m_BottomRight.y - ScreenRect.m_TopLeft.y;
	if(ScreenW <= 0.0f || ScreenH <= 0.0f)
		return;

	const int LocalTeamID = GameClient()->m_Snap.m_SpecInfo.m_Active == 1 && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId != -1 ?
				  GameClient()->m_Teams.Team(GameClient()->m_Snap.m_SpecInfo.m_SpectatorId) :
				  GameClient()->m_Teams.Team(GameClient()->m_Snap.m_LocalClientId);

	int NumInTeam = 0;
	int NumFrozen = 0;
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(!GameClient()->m_Snap.m_apPlayerInfos[i])
			continue;
		if(GameClient()->m_Teams.Team(i) == LocalTeamID)
		{
			NumInTeam++;
			if(GameClient()->m_aClients[i].m_FreezeEnd > 0 || GameClient()->m_aClients[i].m_DeepFrozen)
				NumFrozen++;
		}
	}

	// notify when last alive in team
	if(g_Config.m_EcLastNotify && NumInTeam > 1 && NumInTeam - NumFrozen == 1)
	{
		const float FontSize = 14.0f;
		const float NotifyWidth = TextRender()->TextWidth(FontSize, g_Config.m_EcLastNotifyText, -1, -1.0f);
		TextRender()->TextColor(color_cast<ColorRGBA>(ColorHSLA(g_Config.m_EcLastNotifyColor)));
		TextRender()->Text(ScreenW / 2.0f - NotifyWidth / 2.0f, 4.0f, FontSize, g_Config.m_EcLastNotifyText, -1);
		TextRender()->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));
	}

	// frozen counter text, top center
	if(g_Config.m_EcFrozenTeesText > 0 && NumInTeam > 0)
	{
		char aBuf[64];
		if(g_Config.m_EcFrozenTeesText == 1)
			str_format(aBuf, sizeof(aBuf), "%d / %d", NumInTeam - NumFrozen, NumInTeam);
		else
			str_format(aBuf, sizeof(aBuf), "%d / %d", NumFrozen, NumInTeam);

		const float FontSize = 8.0f;
		const float TextWidth = TextRender()->TextWidth(FontSize, aBuf, -1, -1.0f);
		TextRender()->Text(ScreenW / 2.0f - TextWidth / 2.0f, 12.0f, FontSize, aBuf, -1.0f);
	}

	// frozen tee panel
	if(g_Config.m_EcFrozenTeesHud <= 0 || GameClient()->m_Scoreboard.IsActive())
		return;
	if(LocalTeamID == 0 && g_Config.m_EcFrozenTeesOnlyInTeam)
		return;

	const float TeeSize = (float)g_Config.m_EcFrozenTeesSize;
	const float HudX = ScreenW / 2.0f + 38.0f * (ScreenW / ScreenH) / 1.78f - TeeSize / 2.0f;
	const float HudY = 0.0f;

	int MaxTees = (int)(8.3f * (ScreenW / ScreenH) * 13.0f / TeeSize);
	const int RoomTees = (int)((ScreenW - HudX) / TeeSize);
	MaxTees = std::min(MaxTees, std::max(RoomTees, 1));
	if(MaxTees <= 0)
		return;
	const int MaxRows = g_Config.m_EcFrozenMaxRows;

	std::vector<int> vDisplayClients;
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(!GameClient()->m_Snap.m_apPlayerInfos[i])
			continue;
		if(GameClient()->m_Teams.Team(i) != LocalTeamID)
			continue;
		if(g_Config.m_EcFrozenHudUseWarlist && i != GameClient()->m_aLocalIds[0] && i != GameClient()->m_aLocalIds[1])
		{
			const int Type = GameClient()->m_WarList.m_aCache[i].m_Type;
			if(Type < 0 || Type >= 31 || !(g_Config.m_EcWarlistFrozenTeeFlags & (1 << Type)))
				continue;
		}
		vDisplayClients.push_back(i);
	}
	if(vDisplayClients.empty())
		return;

	const bool Overflow = (int)vDisplayClients.size() > MaxTees * MaxRows;
	std::vector<int> vOrdered;
	if(Overflow)
	{
		for(int Idx : vDisplayClients)
			if(GameClient()->m_aClients[Idx].m_FreezeEnd > 0 || GameClient()->m_aClients[Idx].m_DeepFrozen)
				vOrdered.push_back(Idx);
		for(int Idx : vDisplayClients)
			if(!(GameClient()->m_aClients[Idx].m_FreezeEnd > 0 || GameClient()->m_aClients[Idx].m_DeepFrozen))
				vOrdered.push_back(Idx);
	}
	else
		vOrdered = vDisplayClients;

	const int NumDisplayable = std::min((int)vOrdered.size(), MaxTees * MaxRows);
	const int TotalRows = std::min(MaxRows, (NumDisplayable + MaxTees - 1) / MaxTees);
	const int FirstRowCount = NumDisplayable >= MaxTees ? MaxTees : NumDisplayable;
	const float PanelWidth = TeeSize * FirstRowCount;
	const float PanelHeight = TeeSize + 3.0f + (TotalRows - 1) * TeeSize;

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.0f, 0.0f, 0.0f, 0.5f);
	Graphics()->DrawRectExt(HudX, HudY, PanelWidth, PanelHeight, 5.0f, IGraphics::CORNER_ALL);
	Graphics()->QuadsEnd();

	CTeeRenderInfo FreezeInfo;
	const CSkin *pSkin = GameClient()->m_Skins.Find("x_ninja");
	FreezeInfo.m_OriginalRenderSkin = pSkin->m_OriginalSkin;
	FreezeInfo.m_ColorableRenderSkin = pSkin->m_ColorableSkin;
	FreezeInfo.m_BloodColor = pSkin->m_BloodColor;
	FreezeInfo.m_SkinMetrics = pSkin->m_Metrics;
	FreezeInfo.m_ColorBody = ColorRGBA(1, 1, 1);
	FreezeInfo.m_ColorFeet = ColorRGBA(1, 1, 1);
	FreezeInfo.m_CustomColoredSkin = false;

	const CAnimState *pIdleState = CAnimState::GetIdle();
	float ProgressiveOffset = 0.0f;
	int NumInRow = 0;
	int CurrentRow = 0;

	for(int n = 0; n < NumDisplayable; ++n)
	{
		const int Id = vOrdered[n];
		const bool Frozen = GameClient()->m_aClients[Id].m_FreezeEnd > 0 || GameClient()->m_aClients[Id].m_DeepFrozen;

		NumInRow++;
		if(NumInRow > MaxTees)
		{
			NumInRow = 1;
			ProgressiveOffset = 0.0f;
			CurrentRow++;
		}

		CTeeRenderInfo TeeInfo = GameClient()->m_aClients[Id].m_RenderInfo;
		if(Frozen && !g_Config.m_EcFrozenHudSkins)
			TeeInfo = FreezeInfo;

		TeeInfo.m_Size = TeeSize;
		vec2 OffsetToMid;
		CRenderTools::GetRenderTeeOffsetToRenderedTee(pIdleState, &TeeInfo, OffsetToMid);
		const vec2 TeeRenderPos(HudX + TeeSize / 2.0f + ProgressiveOffset, HudY + TeeSize * 0.7f + CurrentRow * TeeSize);
		float Alpha = 1.0f;
		const CNetObj_Character CurChar = GameClient()->m_aClients[Id].m_RenderCur;

		if(g_Config.m_EcFrozenHudSkins && Frozen)
		{
			Alpha = 0.6f;
			TeeInfo.m_ColorBody.r *= 0.4f;
			TeeInfo.m_ColorBody.g *= 0.4f;
			TeeInfo.m_ColorBody.b *= 0.4f;
			TeeInfo.m_ColorFeet.r *= 0.4f;
			TeeInfo.m_ColorFeet.g *= 0.4f;
			TeeInfo.m_ColorFeet.b *= 0.4f;
		}
		if(Frozen)
			RenderTools()->RenderTee(pIdleState, &TeeInfo, EMOTE_PAIN, vec2(1.0f, 0.0f), TeeRenderPos, Alpha);
		else
			RenderTools()->RenderTee(pIdleState, &TeeInfo, CurChar.m_Emote, vec2(1.0f, 0.0f), TeeRenderPos);

		ProgressiveOffset += TeeSize;
	}
}
