#ifndef GAME_CLIENT_COMPONENTS_DOBINDS_H
#define GAME_CLIENT_COMPONENTS_DOBINDS_H

#include <base/vmath.h>
#include <engine/console.h>
#include <game/client/component.h>

#include <cstdint>

class CDoBinds : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); } // src_do
	void OnConsoleInit() override;
	void OnReset() override;
	void OnRender() override;

	bool JumpLeftActive() const { return m_JumpLeftActive; } // src_do
	bool JumpRightActive() const { return m_JumpRightActive; } // src_do
	bool PseudoflyActive() const { return m_PseudoflyActive; } // src_do

	void FindNearestTeleport();
	void FindNearestFinish();

private:
	struct SMarker
	{
		bool m_Active = false;
		vec2 m_Pos = vec2(0.0f, 0.0f);
		int64_t m_ExpireTime = 0;
		const char *m_pLabel = "";
	};

	bool m_PseudoflyActive = false;
	bool m_JumpLeftActive = false;
	bool m_JumpRightActive = false;
	bool m_DeepflySavedHammer = false;
	bool m_DeepflyOverriding = false;
	int64_t m_NextDeepflyToggleTime = 0;

	SMarker m_TeleMarker;
	SMarker m_FinishMarker;

	void UpdateDeepfly();
	void RenderMarker(const SMarker &Marker, const vec2 &PlayerPos, const ColorRGBA &Color);

	static void ConToggleDeepfly(IConsole::IResult *pResult, void *pUserData);
	static void ConPseudofly(IConsole::IResult *pResult, void *pUserData);
	static void ConToggle45Degrees(IConsole::IResult *pResult, void *pUserData);
	static void ConToggleSmallSens(IConsole::IResult *pResult, void *pUserData);
	static void ConFindTeleport(IConsole::IResult *pResult, void *pUserData);
	static void ConFindFinish(IConsole::IResult *pResult, void *pUserData);
	static void ConJumpLeft(IConsole::IResult *pResult, void *pUserData);
	static void ConJumpRight(IConsole::IResult *pResult, void *pUserData);
};

#endif
