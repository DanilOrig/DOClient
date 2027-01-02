#include "dobinds.h"

#include <base/color.h>
#include <base/math.h>
#include <base/str.h>
#include <base/time.h>
#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/input.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>
#include <game/client/components/chat.h>
#include <game/client/components/controls.h>
#include <game/client/gameclient.h>
#include <game/collision.h>
#include <game/mapitems.h>

#include <cmath>
#include <limits>

void CDoBinds::OnConsoleInit()
{
	Console()->Register("ec_toggle_deepfly", "", CFGFLAG_CLIENT, ConToggleDeepfly, this, "Toggle deepfly mode");
	Console()->Register("+ec_pseudofly", "", CFGFLAG_CLIENT, ConPseudofly, this, "Hold for pseudofly");
	Console()->Register("ec_toggle_45_degrees", "", CFGFLAG_CLIENT, ConToggle45Degrees, this, "Toggle 45-degree aim lock");
	Console()->Register("ec_toggle_small_sens", "", CFGFLAG_CLIENT, ConToggleSmallSens, this, "Toggle small mouse sensitivity");
	Console()->Register("ec_find_teleport", "", CFGFLAG_CLIENT, ConFindTeleport, this, "Show direction to nearest teleport tile");
	Console()->Register("ec_find_finish", "", CFGFLAG_CLIENT, ConFindFinish, this, "Show direction to nearest finish tile");
	Console()->Register("+ec_jump_left", "", CFGFLAG_CLIENT, ConJumpLeft, this, "Hold to jump left");
	Console()->Register("+ec_jump_right", "", CFGFLAG_CLIENT, ConJumpRight, this, "Hold to jump right");
} // src_do

void CDoBinds::OnReset()
{
	m_PseudoflyActive = false;
	m_JumpLeftActive = false;
	m_JumpRightActive = false;
	if(m_DeepflyOverriding)
	{
		g_Config.m_ClDummyHammer = m_DeepflySavedHammer ? 1 : 0;
		m_DeepflyOverriding = false;
	}
	m_TeleMarker.m_Active = false;
	m_FinishMarker.m_Active = false;
} // src_do

void CDoBinds::ConToggleDeepfly(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	g_Config.m_EcDeepfly ^= 1;
	pSelf->GameClient()->m_Chat.Echo(g_Config.m_EcDeepfly ? "Дипфлай: вкл" : "Дипфлай: выкл");
} // src_do

void CDoBinds::ConPseudofly(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	pSelf->m_PseudoflyActive = (pResult->GetInteger(0) != 0);
} // src_do

void CDoBinds::ConToggle45Degrees(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	g_Config.m_Ec45Degrees ^= 1;
	if(g_Config.m_Ec45DegreesEcho)
		pSelf->GameClient()->m_Chat.Echo(g_Config.m_Ec45Degrees ? "45 градусов: вкл" : "45 градусов: выкл");
} // src_do

void CDoBinds::ConToggleSmallSens(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	g_Config.m_EcSmallSens ^= 1;
	if(g_Config.m_EcSmallSensEcho)
		pSelf->GameClient()->m_Chat.Echo(g_Config.m_EcSmallSens ? "Маленькая сенса: вкл" : "Маленькая сенса: выкл");
} // src_do

void CDoBinds::ConFindTeleport(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	pSelf->FindNearestTeleport();
} // src_do

void CDoBinds::ConFindFinish(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	pSelf->FindNearestFinish();
} // src_do

void CDoBinds::ConJumpLeft(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	pSelf->m_JumpLeftActive = (pResult->GetInteger(0) != 0);
} // src_do

void CDoBinds::ConJumpRight(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CDoBinds *>(pUserData);
	pSelf->m_JumpRightActive = (pResult->GetInteger(0) != 0);
} // src_do

void CDoBinds::FindNearestTeleport()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;
	const CTeleTile *pTele = Collision()->TeleLayer();
	if(!pTele)
	{
		GameClient()->m_Chat.Echo("На этой карте нет телепортов");
		return;
	}

	const vec2 PlayerPos = GameClient()->m_LocalCharacterPos;
	const int W = Collision()->GetWidth();
	const int H = Collision()->GetHeight();

	float BestDistSq = std::numeric_limits<float>::max();
	vec2 BestPos(0.0f, 0.0f);
	bool Found = false;

	for(int y = 0; y < H; ++y)
	{
		for(int x = 0; x < W; ++x)
		{
			const CTeleTile &Tile = pTele[y * W + x];
			if(Tile.m_Type == TILE_TELEIN || Tile.m_Type == TILE_TELEINEVIL || Tile.m_Type == TILE_TELEINWEAPON || Tile.m_Type == TILE_TELEINHOOK)
			{
				const vec2 TilePos(x * 32.0f + 16.0f, y * 32.0f + 16.0f);
				const float DistSq = distance_squared(PlayerPos, TilePos);
				if(DistSq < BestDistSq)
				{
					BestDistSq = DistSq;
					BestPos = TilePos;
					Found = true;
				}
			}
		}
	}

	if(!Found)
	{
		GameClient()->m_Chat.Echo("Телепорт не найден");
		return;
	}

	m_TeleMarker.m_Active = true;
	m_TeleMarker.m_Pos = BestPos;
	m_TeleMarker.m_ExpireTime = time_get() + time_freq() * 5;
	m_TeleMarker.m_pLabel = "Телепорт";

	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "Ближайший телепорт: %.0f т. (X: %.0f, Y: %.0f)",
		std::sqrt(BestDistSq) / 32.0f, BestPos.x / 32.0f, BestPos.y / 32.0f);
	GameClient()->m_Chat.Echo(aBuf);
} // src_do

void CDoBinds::FindNearestFinish()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;
	const CTile *pGame = Collision()->GameLayer();
	if(!pGame)
		return;

	const vec2 PlayerPos = GameClient()->m_LocalCharacterPos;
	const int W = Collision()->GetWidth();
	const int H = Collision()->GetHeight();

	float BestDistSq = std::numeric_limits<float>::max();
	vec2 BestPos(0.0f, 0.0f);
	bool Found = false;

	for(int y = 0; y < H; ++y)
	{
		for(int x = 0; x < W; ++x)
		{
			if(pGame[y * W + x].m_Index == TILE_FINISH)
			{
				const vec2 TilePos(x * 32.0f + 16.0f, y * 32.0f + 16.0f);
				const float DistSq = distance_squared(PlayerPos, TilePos);
				if(DistSq < BestDistSq)
				{
					BestDistSq = DistSq;
					BestPos = TilePos;
					Found = true;
				}
			}
		}
	}

	if(!Found)
	{
		GameClient()->m_Chat.Echo("Финиш не найден");
		return;
	}

	m_FinishMarker.m_Active = true;
	m_FinishMarker.m_Pos = BestPos;
	m_FinishMarker.m_ExpireTime = time_get() + time_freq() * 5;
	m_FinishMarker.m_pLabel = "Финиш";

	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "Ближайший финиш: %.0f т. (X: %.0f, Y: %.0f)",
		std::sqrt(BestDistSq) / 32.0f, BestPos.x / 32.0f, BestPos.y / 32.0f);
	GameClient()->m_Chat.Echo(aBuf);
} // src_do

void CDoBinds::UpdateDeepfly()
{
	if(Client()->State() != IClient::STATE_ONLINE)
		return;

	const bool Playing = !GameClient()->m_Chat.IsActive() && !GameClient()->m_Menus.IsActive();
	const bool RmbDown = Input()->KeyIsPressed(KEY_MOUSE_2);
	const bool FireDown = (GameClient()->m_Controls.m_aInputData[g_Config.m_ClDummy].m_Fire & 1) != 0;

	const bool ShouldDeepfly = Playing && (
		(g_Config.m_EcDeepfly && (g_Config.m_EcDeepflyOnRmb ? RmbDown : FireDown)) ||
		m_PseudoflyActive);

	if(ShouldDeepfly)
	{
		if(!m_DeepflyOverriding)
		{
			m_DeepflySavedHammer = (g_Config.m_ClDummyHammer != 0);
			m_DeepflyOverriding = true;
			m_NextDeepflyToggleTime = 0;
		}
		const int64_t Now = time_get();
		if(Now >= m_NextDeepflyToggleTime)
		{
			g_Config.m_ClDummyHammer ^= 1;
			m_NextDeepflyToggleTime = Now + time_freq() / 25;
		}
	}
	else if(m_DeepflyOverriding)
	{
		g_Config.m_ClDummyHammer = m_DeepflySavedHammer ? 1 : 0;
		m_DeepflyOverriding = false;
	}
} // src_do

void CDoBinds::RenderMarker(const SMarker &Marker, const vec2 &PlayerPos, const ColorRGBA &Color)
{
	if(!Marker.m_Active)
		return;

	const int64_t Now = time_get();
	if(Now >= Marker.m_ExpireTime)
		return;

	const float Remaining = static_cast<float>(Marker.m_ExpireTime - Now) / static_cast<float>(time_freq());
	const float Alpha = std::clamp(Remaining, 0.0f, 1.0f);

	const vec2 Diff = Marker.m_Pos - PlayerPos;
	const float Dist = length(Diff);
	if(Dist < 8.0f)
		return;

	const vec2 Dir = Diff / Dist;
	const vec2 Start = PlayerPos + Dir * 48.0f;
	const vec2 Tip = PlayerPos + Dir * 92.0f;
	const vec2 Perp(-Dir.y, Dir.x);
	const vec2 WingL = Tip - Dir * 14.0f + Perp * 8.0f;
	const vec2 WingR = Tip - Dir * 14.0f - Perp * 8.0f;

	Graphics()->TextureClear();
	Graphics()->LinesBegin();
	Graphics()->SetColor(Color.WithAlpha(Alpha));
	IGraphics::CLineItem aLines[3] = {
		IGraphics::CLineItem(Start.x, Start.y, Tip.x, Tip.y),
		IGraphics::CLineItem(Tip.x, Tip.y, WingL.x, WingL.y),
		IGraphics::CLineItem(Tip.x, Tip.y, WingR.x, WingR.y)};
	Graphics()->LinesDraw(aLines, 3);
	Graphics()->LinesEnd();

	char aLabel[64];
	str_format(aLabel, sizeof(aLabel), "%s: %.0f т.", Marker.m_pLabel, Dist / 32.0f);
	const vec2 TextPos = Tip + Dir * 12.0f;
	TextRender()->TextColor(Color.WithAlpha(Alpha));
	TextRender()->TextOutlineColor(ColorRGBA(0.0f, 0.0f, 0.0f, 0.7f * Alpha));
	TextRender()->Text(TextPos.x - TextRender()->TextWidth(12.0f, aLabel, -1, -1.0f) * 0.5f, TextPos.y - 6.0f, 12.0f, aLabel, -1.0f);
	TextRender()->TextColor(TextRender()->DefaultTextColor());
	TextRender()->TextOutlineColor(TextRender()->DefaultTextOutlineColor());
} // src_do

void CDoBinds::OnRender()
{
	UpdateDeepfly();

	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	const int64_t Now = time_get();
	if(m_TeleMarker.m_Active && Now >= m_TeleMarker.m_ExpireTime)
		m_TeleMarker.m_Active = false;
	if(m_FinishMarker.m_Active && Now >= m_FinishMarker.m_ExpireTime)
		m_FinishMarker.m_Active = false;

	if(!m_TeleMarker.m_Active && !m_FinishMarker.m_Active)
		return;

	const vec2 PlayerPos = GameClient()->m_LocalCharacterPos;
	RenderMarker(m_TeleMarker, PlayerPos, ColorRGBA(0.35f, 0.75f, 1.0f, 1.0f));
	RenderMarker(m_FinishMarker, PlayerPos, ColorRGBA(0.35f, 1.0f, 0.55f, 1.0f));
} // src_do
