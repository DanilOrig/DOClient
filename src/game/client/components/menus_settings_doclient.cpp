#include "menus.h"

#include <base/str.h>
#include <game/client/ui_listbox.h>
#include <algorithm>
#include <base/time.h>

#include <engine/serverbrowser.h>
#include <engine/shared/config.h>

#include <game/client/components/chat.h>
#include <game/client/components/items.h>
#include <game/client/gameclient.h>
#include <game/client/perf.h>

#include <cctype>
#include <iterator>
#include <vector>

static void ConToggleConfig(IConsole::IResult *pResult, void *pUserData)
{
	int *pValue = static_cast<int *>(pUserData);
	*pValue = !*pValue;
}

static void ConToggleNoCopyWeapon(IConsole::IResult *pResult, void *pUserData)
{
	IConsole *pConsole = static_cast<IConsole *>(pUserData);
	g_Config.m_EcNoCopyWeapon ^= 1;
	pConsole->Print(IConsole::OUTPUT_LEVEL_STANDARD, "doclient", g_Config.m_EcNoCopyWeapon ? "Do not copy weapon: on" : "Do not copy weapon: off");
}

static void ConToggleClientTypes(IConsole::IResult *pResult, void *pUserData)
{
	IConsole *pConsole = static_cast<IConsole *>(pUserData);
	g_Config.m_EcClientTypes ^= 1;
	pConsole->Print(IConsole::OUTPUT_LEVEL_STANDARD, "doclient", g_Config.m_EcClientTypes ? "Client types: on" : "Client types: off");
}

static void ConToggleCustomCommunities(IConsole::IResult *pResult, void *pUserData)
{
	CGameClient *pGameClient = static_cast<CGameClient *>(pUserData);
	g_Config.m_EcCustomCommunities ^= 1;
	pGameClient->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "doclient", g_Config.m_EcCustomCommunities ? "Custom communities: on" : "Custom communities: off");
	pGameClient->ServerBrowser()->ReloadCommunities();
}

static void ConToggleHighPriority(IConsole::IResult *pResult, void *pUserData)
{
	CGameClient *pGameClient = static_cast<CGameClient *>(pUserData);
	g_Config.m_EcHighPriority ^= 1;
	pGameClient->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "doclient", g_Config.m_EcHighPriority ? "High process priority: on" : "High process priority: off");
	ApplyPerformanceSettings();
}

static void ConToggleDiscordLowPriority(IConsole::IResult *pResult, void *pUserData)
{
	CGameClient *pGameClient = static_cast<CGameClient *>(pUserData);
	g_Config.m_EcDiscordLowPriority ^= 1;
	pGameClient->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "doclient", g_Config.m_EcDiscordLowPriority ? "Lower Discord priority: on" : "Lower Discord priority: off");
	ApplyPerformanceSettings();
}
void CMenus::RegisterDOClientCommands()
{
	Console()->Register("ec_toggle_dummy_show_position", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcDummyShowPosition, "Toggle dummy position display in the movement information");
	Console()->Register("ec_toggle_dummy_show_speed", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcDummyShowSpeed, "Toggle dummy speed display in the movement information");
	Console()->Register("ec_toggle_dummy_show_angle", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcDummyShowAngle, "Toggle dummy target angle display in the movement information");
	Console()->Register("ec_toggle_dummy_advanced_actions", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcDummyAdvancedActions, "Toggle advanced dummy actions display");
	Console()->Register("ec_toggle_swap_timer", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcSwapTimer, "Toggle swap timer display");
	Console()->Register("ec_toggle_no_copy_weapon", "", CFGFLAG_CLIENT, ConToggleNoCopyWeapon, Console(), "Toggle not copying weapon selection to the dummy");
	Console()->Register("ec_toggle_fast_input", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcFastInput, "Toggle fast input");
	Console()->Register("ec_toggle_fast_input_others", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcFastInputOthers, "Toggle fast input for other tees");
	Console()->Register("ec_toggle_fast_input_repredict_hook", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcFastInputRepredictHook, "Toggle fast input hook reprediction");
	Console()->Register("ec_toggle_sub_tick_aiming", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_ClSubTickAiming, "Toggle sub-tick aiming");
	Console()->Register("ec_toggle_client_types", "", CFGFLAG_CLIENT, ConToggleClientTypes, Console(), "Toggle client type tags");
	Console()->Register("ec_toggle_chat_translate", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatTranslate, "Toggle translation of incoming chat messages");
	Console()->Register("ec_toggle_chat_translate_outgoing", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatTranslateOutgoing, "Toggle translation of own chat messages");
	Console()->Register("ec_toggle_chat_translate_apostrophes", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatTranslateApostrophes, "Toggle removing apostrophes from translated chat");
	Console()->Register("ec_toggle_chat_translate_show_original", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatTranslateShowOriginal, "Toggle showing the original message below the translated one");
	Console()->Register("ec_toggle_high_priority", "", CFGFLAG_CLIENT, ConToggleHighPriority, GameClient(), "Toggle high priority for the client process");	Console()->Register("ec_toggle_visual_remove_hammer_effect", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcVisualRemoveHammerEffect, "Toggle removing the hammer hit explosion effect");
	Console()->Register("ec_toggle_laser_glow", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcLaserGlow, "Toggle enhanced laser glow effect");
	Console()->Register("ec_toggle_discord_low_priority", "", CFGFLAG_CLIENT, ConToggleDiscordLowPriority, GameClient(), "Toggle lowering the priority of Discord processes");
	Console()->Register("ec_toggle_chat_mouse_selection", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatMouseSelection, "Toggle mouse cursor and message selection while the chat is open");
	Console()->Register("ec_toggle_chat_history", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatHistory, "Toggle chat history scrolling while the chat is open");
	Console()->Register("ec_toggle_ui_animations", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcUiAnimations, "Toggle smooth UI animations");
	Console()->Register("ec_toggle_chat_animation", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatAnimation, "Toggle chat animations");
	Console()->Register("ec_toggle_menu_animation", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcMenuAnimation, "Toggle menu and tab animations");
	Console()->Register("ec_toggle_emote_animation", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcEmoteAnimation, "Toggle emote menu animation");
	Console()->Register("ec_toggle_custom_communities", "", CFGFLAG_CLIENT, ConToggleCustomCommunities, GameClient(), "Toggle the custom communities list in the server browser");
	Console()->Register("ec_toggle_tabbed_out_msg", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcTabbedOutMsg, "Toggle auto reply when pinged while tabbed out");
	Console()->Register("ec_toggle_reply_muted", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcReplyMuted, "Toggle auto reply to muted players");
	Console()->Register("ec_toggle_outline", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcOutline, "Toggle map tile outlines");
	Console()->Register("ec_toggle_tee_trail", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcTeeTrail, "Toggle tee trails");
	Console()->Register("ec_toggle_chat_bubbles", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcChatBubbles, "Toggle chat bubbles above players");
	Console()->Register("ec_toggle_frozen_tees_hud", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcFrozenTeesHud, "Toggle frozen tee HUD");
	Console()->Register("ec_toggle_rainbow_tees", "", CFGFLAG_CLIENT, ConToggleConfig, &g_Config.m_EcRainbowTees, "Toggle rainbow tee colors");
}

void CMenus::RenderDOClientSettings(CUIRect MainView)
{
	static CScrollRegion s_ScrollRegion;
	CScrollRegionParams ScrollParams;
	ScrollParams.m_ScrollbarThickness = 20.0f;
	ScrollParams.m_ScrollbarMargin = 5.0f;
	ScrollParams.m_ScrollUnit = 60.0f;
	const CUIRect PageView = MainView;
	s_ScrollRegion.Begin(&MainView, &ScrollParams);
	const float ContentTop = MainView.y;

	CUIRect LeftColumn, RightColumn;
	MainView.VSplitMid(&LeftColumn, &RightColumn, 14.0f);

	const int DummyRows = 6;
	const int SwapRows = 2;
	const int ChatRows = 2;
	int AutoReplyRows = 2; // tabbed-out toggle + muted toggle
	if(g_Config.m_EcTabbedOutMsg)
		AutoReplyRows += 1; // tabbed-out message edit box
	if(g_Config.m_EcReplyMuted)
		AutoReplyRows += 1; // muted message edit box
	const int PerfRows = 2;
	int InputRows = 3; // fast input, value slider, sub-tick aiming
	if(g_Config.m_EcFastInput)
	{
		InputRows += 1; // apply to other tees
		if(!g_Config.m_ClSubTickAiming)
			InputRows += 1; // hook reprediction
	}
	int ClientRows = 6; // tags, name plate tags, BestClient, spectators, communities, credit
	if(g_Config.m_EcShowSpectators)
		ClientRows += 2; // names checkbox + offset slider
	const int TranslateRows = 5;

	// card height: top padding + heading + rows + bottom padding
	auto CardHeight = [](int Rows) { return 42.0f + Rows * 20.0f; };


	CUIRect DummyCard, SwapCard, ChatCard, AutoReplyCard, PerfCard, PingCard, InputCard, ClientCard, TranslateCard, BindsCard;
	LeftColumn.HSplitTop(CardHeight(DummyRows), &DummyCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(SwapRows), &SwapCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(ChatRows), &ChatCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(AutoReplyRows), &AutoReplyCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(PerfRows), &PerfCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
#if defined(CONF_FAKEPING)
	LeftColumn.HSplitTop(CardHeight(3), &PingCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
#endif

	RightColumn.HSplitTop(CardHeight(InputRows), &InputCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(ClientRows), &ClientCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(TranslateRows), &TranslateCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(19), &BindsCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);

	auto DrawCard = [&](const CUIRect &Card, const char *pTitle) {
		Card.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.30f), IGraphics::CORNER_ALL, 10.0f);
		CUIRect Inner;
		Card.Margin(10.0f, &Inner);
		CUIRect Title;
		Inner.HSplitTop(22.0f, &Title, &Inner);
		Ui()->DoLabel(&Title, pTitle, 16.0f, TEXTALIGN_MC);
		return Inner;
	};

	CUIRect Column = DrawCard(DummyCard, "Дамми");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcDummyShowPosition, "Показывать позицию дамми", &g_Config.m_EcDummyShowPosition, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcDummyShowSpeed, "Показывать скорость дамми", &g_Config.m_EcDummyShowSpeed, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcDummyShowAngle, "Показывать угол дамми", &g_Config.m_EcDummyShowAngle, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcDummyAdvancedActions, "Улучшенные действия дамми", &g_Config.m_EcDummyAdvancedActions, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcNoCopyWeapon, "Не копировать оружие", &g_Config.m_EcNoCopyWeapon, &Column, 20.0f);
	{
		static CButtonContainer s_NoCopyWeaponButton;
		static CButtonContainer s_NoCopyWeaponClearButton;
		static const char *s_pNoCopyWeaponCommand = "ec_toggle_no_copy_weapon";

		int BoundKey = KEY_UNKNOWN;
		for(int Key = KEY_FIRST; Key < KEY_LAST; Key++)
		{
			const char *pBind = GameClient()->m_Binds.Get(Key, KeyModifier::NONE);
			if(pBind != nullptr && str_comp(pBind, s_pNoCopyWeaponCommand) == 0)
			{
				BoundKey = Key;
				break;
			}
		}

		CUIRect BindRow;
		Column.HSplitTop(20.0f, &BindRow, &Column);
		const CKeyBinder::CKeyReaderResult Result = GameClient()->m_KeyBinder.DoKeyReader(&s_NoCopyWeaponButton, &s_NoCopyWeaponClearButton, &BindRow, CBindSlot(BoundKey, KeyModifier::NONE), false);
		if(!Result.m_Aborted && Result.m_Bind.m_Key != KEY_UNKNOWN && Result.m_Bind.m_Key != BoundKey)
			GameClient()->m_Binds.Bind(Result.m_Bind.m_Key, s_pNoCopyWeaponCommand);
	}

	Column = DrawCard(SwapCard, "Swap Time");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSwapTimer, "Показывать таймер свапа", &g_Config.m_EcSwapTimer, &Column, 20.0f);
	Ui()->DoLabel(&Column, "панель появляется внизу по центру", 9.0f, TEXTALIGN_ML);
	CUIRect Slider; // reused by the cards below

	Column = DrawCard(ChatCard, "Чат");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatMouseSelection, "Мышь и выделение в чате", &g_Config.m_EcChatMouseSelection, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatHistory, "История чата (колесо, PgUp/PgDn)", &g_Config.m_EcChatHistory, &Column, 20.0f);

	Column = DrawCard(AutoReplyCard, "Автоответ");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcTabbedOutMsg, "Отвечать, когда свёрнут", &g_Config.m_EcTabbedOutMsg, &Column, 20.0f);
	if(g_Config.m_EcTabbedOutMsg)
	{
		CUIRect AutoReplyEdit;
		Column.HSplitTop(20.0f, &AutoReplyEdit, &Column);
		static CLineInput s_AutoReplyInput(g_Config.m_EcAutoReplyMsg, sizeof(g_Config.m_EcAutoReplyMsg));
		s_AutoReplyInput.SetEmptyText("I'm currently tabbed out");
		Ui()->DoEditBox(&s_AutoReplyInput, &AutoReplyEdit, 14.0f);
	}
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcReplyMuted, "Отвечать замьюченным", &g_Config.m_EcReplyMuted, &Column, 20.0f);
	if(g_Config.m_EcReplyMuted)
	{
		CUIRect AutoReplyMutedEdit;
		Column.HSplitTop(20.0f, &AutoReplyMutedEdit, &Column);
		static CLineInput s_AutoReplyMutedInput(g_Config.m_EcAutoReplyMutedMsg, sizeof(g_Config.m_EcAutoReplyMutedMsg));
		s_AutoReplyMutedInput.SetEmptyText("I can't see your messages, you're muted");
		Ui()->DoEditBox(&s_AutoReplyMutedInput, &AutoReplyMutedEdit, 14.0f);
	}

	Column = DrawCard(PerfCard, "Производительность");
	if(DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcHighPriority, "Высокий приоритет процесса DDNet", &g_Config.m_EcHighPriority, &Column, 20.0f))
		ApplyPerformanceSettings();
	if(DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcDiscordLowPriority, "Понизить приоритет процесса Discord", &g_Config.m_EcDiscordLowPriority, &Column, 20.0f))
		ApplyPerformanceSettings();


#if defined(CONF_FAKEPING)
	Column = DrawCard(PingCard, "Пинг");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFakePingEnabled, "Включить фейк-пинг", &g_Config.m_EcFakePingEnabled, &Column, 20.0f);
	CUIRect PingSlider;
	Column.HSplitTop(20.0f, &PingSlider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcFakePing, &g_Config.m_EcFakePing, &PingSlider, "Пинг (мс):", 0, 1000, &CUi::ms_LinearScrollbarScale, CUi::SCROLLBAR_OPTION_NOCLAMPVALUE);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFakePingFixed, "Фиксированный пинг (как в табе)", &g_Config.m_EcFakePingFixed, &Column, 20.0f);
	if(g_Config.m_EcFakePingFixed)
	{
		CUIRect TargetSlider;
		Column.HSplitTop(20.0f, &TargetSlider, &Column);
		Ui()->DoScrollbarOption(&g_Config.m_EcFakePingTarget, &g_Config.m_EcFakePingTarget, &TargetSlider, "Показывать (мс):", 0, 1000, &CUi::ms_LinearScrollbarScale, CUi::SCROLLBAR_OPTION_NOCLAMPVALUE);
	}

#endif

	Column = DrawCard(InputCard, "Ввод");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFastInput, "Fast Input (уменьшает визуальную задержку)", &g_Config.m_EcFastInput, &Column, 20.0f);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcFastInputAmount, &g_Config.m_EcFastInputAmount, &Slider, "Кол.:", 1, 40, &CUi::ms_LinearScrollbarScale, CUi::SCROLLBAR_OPTION_NOCLAMPVALUE);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_ClSubTickAiming, "Sub-Tick aiming", &g_Config.m_ClSubTickAiming, &Column, 20.0f);
	if(g_Config.m_EcFastInput)
	{
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFastInputOthers, "Fast Input для остальных", &g_Config.m_EcFastInputOthers, &Column, 20.0f);
		if(!g_Config.m_ClSubTickAiming)
			DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFastInputRepredictHook, "Repredict при смене направления хука в середине тика (может лагать)", &g_Config.m_EcFastInputRepredictHook, &Column, 20.0f);
	}

	Column = DrawCard(ClientCard, "Клиенты");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcClientTypes, "Показывать теги клиентов", &g_Config.m_EcClientTypes, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcClientTypesNamePlates, "Теги клиентов в нейм-плейтах", &g_Config.m_EcClientTypesNamePlates, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcClientTypesBestClient, "Определять BestClient по списку", &g_Config.m_EcClientTypesBestClient, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcShowSpectators, "Показывать кто за мной наблюдает", &g_Config.m_EcShowSpectators, &Column, 20.0f);
	if(g_Config.m_EcShowSpectators)
	{
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSpectatorsShowNames, "Показывать ники наблюдателей", &g_Config.m_EcSpectatorsShowNames, &Column, 20.0f);
		CUIRect SpecSlider;
		Column.HSplitTop(20.0f, &SpecSlider, &Column);
		Ui()->DoScrollbarOption(&g_Config.m_EcSpectatorsOffsetY, &g_Config.m_EcSpectatorsOffsetY, &SpecSlider, "Отступ сверху:", 0, 400, &CUi::ms_LinearScrollbarScale, 0);
	}
	if(DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcCustomCommunities, "Сообщества BestClient", &g_Config.m_EcCustomCommunities, &Column, 20.0f))
		ServerBrowser()->ReloadCommunities();
	{
		CUIRect Credit;
		Column.HSplitTop(20.0f, &Credit, &Column);
		Ui()->DoLabel(&Credit, "Данные: TaterClient/ddnet-custom-communities", 9.0f, TEXTALIGN_ML);
	}

	Column = DrawCard(TranslateCard, "Перевод чата");
	std::vector<const char *> vpLanguageNames;
	for(int i = 0; i < CChat::NumTranslateLanguages(); i++)
		vpLanguageNames.push_back(CChat::TranslateLanguageName(i));

	static CUi::SDropDownState s_IncomingDropDownState;
	static CUi::SDropDownState s_OutgoingDropDownState;
	CUIRect Row, CheckRect, DropRect;

	Column.HSplitTop(20.0f, &Row, &Column);
	Row.VSplitMid(&CheckRect, &DropRect, 0.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatTranslate, "Входящие", &g_Config.m_EcChatTranslate, &CheckRect, 20.0f);
	const int IncomingSelected = CChat::TranslateLanguageIndexOf(g_Config.m_EcChatTranslateTarget);
	const int IncomingNew = Ui()->DoDropDown(&DropRect, IncomingSelected, vpLanguageNames.data(), (int)vpLanguageNames.size(), s_IncomingDropDownState);
	if(IncomingNew != IncomingSelected)
		str_copy(g_Config.m_EcChatTranslateTarget, CChat::TranslateLanguageCode(IncomingNew));

	Column.HSplitTop(20.0f, &Row, &Column);
	Row.VSplitMid(&CheckRect, &DropRect, 0.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatTranslateOutgoing, "Свои сообщения", &g_Config.m_EcChatTranslateOutgoing, &CheckRect, 20.0f);
	const int OutgoingSelected = CChat::TranslateLanguageIndexOf(g_Config.m_EcChatTranslateOutTarget);
	const int OutgoingNew = Ui()->DoDropDown(&DropRect, OutgoingSelected, vpLanguageNames.data(), (int)vpLanguageNames.size(), s_OutgoingDropDownState);
	if(OutgoingNew != OutgoingSelected)
		str_copy(g_Config.m_EcChatTranslateOutTarget, CChat::TranslateLanguageCode(OutgoingNew));

	Column.HSplitTop(20.0f, &Row, &Column);
	{
		static const char *s_apBackendNames[] = {"Auto", "Bing", "Google"};
		static CUi::SDropDownState s_BackendDropDownState;
		CUIRect BackendLabel, BackendDrop;
		Row.VSplitLeft(60.0f, &BackendLabel, &BackendDrop);
		Ui()->DoLabel(&BackendLabel, "Бэкенд:", 10.0f, TEXTALIGN_ML);
		const int BackendNew = Ui()->DoDropDown(&BackendDrop, g_Config.m_EcChatTranslateBackend, s_apBackendNames, (int)std::size(s_apBackendNames), s_BackendDropDownState);
		if(BackendNew != g_Config.m_EcChatTranslateBackend)
			g_Config.m_EcChatTranslateBackend = BackendNew;
	}

	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatTranslateApostrophes, "Убрать апострофы", &g_Config.m_EcChatTranslateApostrophes, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatTranslateShowOriginal, "Показывать оригинал снизу", &g_Config.m_EcChatTranslateShowOriginal, &Column, 20.0f);

	// ***** Binds card (src_do) ***** //
	Column = DrawCard(BindsCard, "Бинды");
	{
		auto DrawBindRow = [&](const char *pLabel, const char *pCmd, CButtonContainer *pBindBtn, CButtonContainer *pClearBtn) {
			CUIRect Row, LabelRect, KeyRect;
			Column.HSplitTop(20.0f, &Row, &Column);
			Row.VSplitMid(&LabelRect, &KeyRect, 8.0f);
			Ui()->DoLabel(&LabelRect, pLabel, 13.0f, TEXTALIGN_ML);
			int BoundKey = KEY_UNKNOWN;
			for(int Key = 0; Key < KEY_LAST; ++Key)
			{
				if(str_comp(GameClient()->m_Binds.Get(CBindSlot(Key, KeyModifier::NONE)), pCmd) == 0)
				{
					BoundKey = Key;
					break;
				}
			}
			const CKeyBinder::CKeyReaderResult Result = GameClient()->m_KeyBinder.DoKeyReader(pBindBtn, pClearBtn, &KeyRect, CBindSlot(BoundKey, KeyModifier::NONE), false);
			if(!Result.m_Aborted && Result.m_Bind.m_Key != BoundKey)
			{
				if(Result.m_Bind.m_Key == KEY_UNKNOWN)
				{
					if(BoundKey != KEY_UNKNOWN)
						GameClient()->m_Binds.Bind(BoundKey, "");
				}
				else
				{
					GameClient()->m_Binds.Bind(Result.m_Bind.m_Key, pCmd);
				}
			}
		}; // src_do

		auto DrawSubHeader = [&](const char *pTitle) {
			CUIRect HeaderRect;
			Column.HSplitTop(18.0f, &HeaderRect, &Column);
			HeaderRect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.07f), IGraphics::CORNER_ALL, 4.0f);
			Ui()->DoLabel(&HeaderRect, pTitle, 11.0f, TEXTALIGN_MC);
			Column.HSplitTop(2.0f, nullptr, &Column);
		}; // src_do

		static CButtonContainer s_aBindBtns[8];
		static CButtonContainer s_aClearBtns[8];

		DrawSubHeader("Флай и дамми");
		DrawBindRow("Вкл/Выкл Дипфлай", "ec_toggle_deepfly", &s_aBindBtns[0], &s_aClearBtns[0]);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcDeepflyOnRmb, "Дипфлай на ПКМ", &g_Config.m_EcDeepflyOnRmb, &Column, 20.0f);
		DrawBindRow("Псевдо флай", "+ec_pseudofly", &s_aBindBtns[1], &s_aClearBtns[1]);

		DrawSubHeader("Прицел 45°");
		DrawBindRow("Вкл/Выкл 45 градусов", "ec_toggle_45_degrees", &s_aBindBtns[2], &s_aClearBtns[2]);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_Ec45Degrees, "Активно: 45 градусов", &g_Config.m_Ec45Degrees, &Column, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_Ec45DegreesEcho, "Echo 45 градусов", &g_Config.m_Ec45DegreesEcho, &Column, 20.0f);

		DrawSubHeader("Чувствительность мыши");
		DrawBindRow("Маленькая сенса", "ec_toggle_small_sens", &s_aBindBtns[3], &s_aClearBtns[3]);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSmallSens, "Активно: маленькая сенса", &g_Config.m_EcSmallSens, &Column, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSmallSensEcho, "Echo маленькой сенсы", &g_Config.m_EcSmallSensEcho, &Column, 20.0f);
		Column.HSplitTop(20.0f, &Slider, &Column);
		Ui()->DoScrollbarOption(&g_Config.m_EcSmallSensFactor, &g_Config.m_EcSmallSensFactor, &Slider, "Множитель (%)", 5, 100, &CUi::ms_LinearScrollbarScale, 0);

		DrawSubHeader("Поиск на карте");
		DrawBindRow("Найти телепорт", "ec_find_teleport", &s_aBindBtns[4], &s_aClearBtns[4]);
		DrawBindRow("Найти финиш", "ec_find_finish", &s_aBindBtns[5], &s_aClearBtns[5]);

		DrawSubHeader("Прыжки");
		DrawBindRow("Прыжок влево", "+ec_jump_left", &s_aBindBtns[6], &s_aClearBtns[6]);
		DrawBindRow("Прыжок вправо", "+ec_jump_right", &s_aBindBtns[7], &s_aClearBtns[7]);
	}

	const float UsedHeight = std::max(PageView.h - LeftColumn.h, PageView.h - RightColumn.h);
	CUIRect ContentRect = {PageView.x, ContentTop, PageView.w, UsedHeight};
	s_ScrollRegion.AddRect(ContentRect);
	s_ScrollRegion.End();
}

void CMenus::RenderDOClientVisual(CUIRect MainView)
{
	static CScrollRegion s_ScrollRegion;
	CScrollRegionParams ScrollParams;
	ScrollParams.m_ScrollbarThickness = 20.0f;
	ScrollParams.m_ScrollbarMargin = 5.0f;
	ScrollParams.m_ScrollUnit = 60.0f;
	const CUIRect PageView = MainView;
	s_ScrollRegion.Begin(&MainView, &ScrollParams);
	const float ContentTop = MainView.y;

	CUIRect LeftColumn, RightColumn;
	MainView.VSplitMid(&LeftColumn, &RightColumn, 14.0f);

	auto CardHeight = [](int Rows) { return 42.0f + Rows * 20.0f; };

	// row counts for the cards added below (must match drawing)
	int OutlineRows = 1;
	{
		const bool aOutlineEnabled[5] = {g_Config.m_EcOutlineFreeze != 0, g_Config.m_EcOutlineUnfreeze != 0, g_Config.m_EcOutlineSolid != 0, g_Config.m_EcOutlineTele != 0, g_Config.m_EcOutlineKill != 0};
		for(int i = 0; i < 5; i++)
			OutlineRows += 1 + (aOutlineEnabled[i] ? 2 : 0);
	}
	int FrozenRows = 8;
	if(g_Config.m_EcLastNotify)
		FrozenRows += 2;
	CUIRect AnimCard, LaserCard, OutlineCard, RainbowCard, VisualCard, EdgeCard, GradientCard, TrailCard, BubbleCard, FrozenCard, SharedGunpacksCard;
	LeftColumn.HSplitTop(CardHeight(4), &AnimCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(2) + 108.0f, &LaserCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(OutlineRows), &OutlineCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(6), &RainbowCard, &LeftColumn);
	LeftColumn.HSplitTop(12.0f, nullptr, &LeftColumn);
	LeftColumn.HSplitTop(CardHeight(8), &GradientCard, &LeftColumn);

	RightColumn.HSplitTop(CardHeight(1), &VisualCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(6), &EdgeCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(9), &TrailCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(5), &BubbleCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(FrozenRows), &FrozenCard, &RightColumn);
	RightColumn.HSplitTop(12.0f, nullptr, &RightColumn);
	RightColumn.HSplitTop(CardHeight(10), &SharedGunpacksCard, &RightColumn);

	auto DrawCard = [&](const CUIRect &Card, const char *pTitle) {
		Card.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.30f), IGraphics::CORNER_ALL, 10.0f);
		CUIRect Inner;
		Card.Margin(10.0f, &Inner);
		CUIRect Title;
		Inner.HSplitTop(22.0f, &Title, &Inner);
		Ui()->DoLabel(&Title, pTitle, 16.0f, TEXTALIGN_MC);
		return Inner;
	};

	CUIRect Slider;
	CUIRect Column;
	Column = DrawCard(AnimCard, "Анимации");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcUiAnimations, "Плавный интерфейс", &g_Config.m_EcUiAnimations, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatAnimation, "Анимации чата (открытие, сообщения, ввод)", &g_Config.m_EcChatAnimation, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcMenuAnimation, "Анимации меню и вкладок", &g_Config.m_EcMenuAnimation, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcEmoteAnimation, "Анимация меню эмоций", &g_Config.m_EcEmoteAnimation, &Column, 20.0f);

	Column = DrawCard(LaserCard, "Лазер");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcLaserGlow, "Улучшенные лазеры (свечение)", &g_Config.m_EcLaserGlow, &Column, 20.0f);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcLaserGlowIntensity, &g_Config.m_EcLaserGlowIntensity, &Slider, "Интенсивность", 0, 100, &CUi::ms_LinearScrollbarScale, 0);
	{
		CUIRect Preview;
		Column.HSplitTop(48.0f, &Preview, &Column);
		Preview.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.35f), IGraphics::CORNER_ALL, 6.0f);
		Preview.Margin(6.0f, &Preview);
		DoLaserPreview(&Preview, ColorHSLA(g_Config.m_ClLaserRifleOutlineColor), ColorHSLA(g_Config.m_ClLaserRifleInnerColor), LASERTYPE_RIFLE);
		Column.HSplitTop(4.0f, nullptr, &Column);
		CUIRect PreviewShotgun;
		Column.HSplitTop(48.0f, &PreviewShotgun, &Column);
		PreviewShotgun.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.35f), IGraphics::CORNER_ALL, 6.0f);
		PreviewShotgun.Margin(6.0f, &PreviewShotgun);
		DoLaserPreview(&PreviewShotgun, ColorHSLA(g_Config.m_ClLaserShotgunOutlineColor), ColorHSLA(g_Config.m_ClLaserShotgunInnerColor), LASERTYPE_SHOTGUN);
	}

	Column = DrawCard(OutlineCard, "Обводка тайлов");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcOutline, "Включить обводку", &g_Config.m_EcOutline, &Column, 20.0f);
	{
		struct SOutlineType
		{
			const char *m_pLabel;
			int *m_pEnable;
			int *m_pWidth;
			unsigned int *m_pColor;
		};
		const SOutlineType aOutlineTypes[5] = {
			{"Заморозка", &g_Config.m_EcOutlineFreeze, &g_Config.m_EcOutlineWidthFreeze, &g_Config.m_EcOutlineColorFreeze},
			{"Разморозка", &g_Config.m_EcOutlineUnfreeze, &g_Config.m_EcOutlineWidthUnfreeze, &g_Config.m_EcOutlineColorUnfreeze},
			{"Твёрдая", &g_Config.m_EcOutlineSolid, &g_Config.m_EcOutlineWidthSolid, &g_Config.m_EcOutlineColorSolid},
			{"Телепорты", &g_Config.m_EcOutlineTele, &g_Config.m_EcOutlineWidthTele, &g_Config.m_EcOutlineColorTele},
			{"Смерть", &g_Config.m_EcOutlineKill, &g_Config.m_EcOutlineWidthKill, &g_Config.m_EcOutlineColorKill}};
		for(const SOutlineType &Type : aOutlineTypes)
		{
			DoButton_CheckBoxAutoVMarginAndSet(Type.m_pEnable, Type.m_pLabel, Type.m_pEnable, &Column, 20.0f);
			if(*Type.m_pEnable)
			{
				CUIRect ColorRow, ColorSquare, ColorLabel;
				Column.HSplitTop(20.0f, &ColorRow, &Column);
				ColorRow.VSplitRight(24.0f, &ColorRow, &ColorSquare);
				ColorSquare.Margin(2.0f, &ColorSquare);
				Ui()->DoLabel(&ColorRow, "Цвет:", 14.0f, TEXTALIGN_ML);
				DoButton_ColorPicker(&ColorSquare, Type.m_pColor, true);
				CUIRect WidthSlider;
				Column.HSplitTop(20.0f, &WidthSlider, &Column);
				Ui()->DoScrollbarOption(Type.m_pWidth, Type.m_pWidth, &WidthSlider, "Ширина", 1, 16, &CUi::ms_LinearScrollbarScale, 0);
			}
		}
	}

	Column = DrawCard(RainbowCard, "Радуга");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcRainbowTees, "Радужные ти", &g_Config.m_EcRainbowTees, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcRainbowHook, "Радужный крюк", &g_Config.m_EcRainbowHook, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcRainbowWeapon, "Радужное оружие", &g_Config.m_EcRainbowWeapon, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcRainbowOthers, "Радуга для других игроков", &g_Config.m_EcRainbowOthers, &Column, 20.0f);
	{
		static CButtonContainer s_aRainbowModeButtons[4];
		CUIRect ModeRow;
		Column.HSplitTop(20.0f, &ModeRow, &Column);
		const char *apModeNames[4] = {"Радуга", "Пульс", "Темнота", "Случайный"};
		const float ModeWidth = ModeRow.w / 4.0f;
		for(int Mode = 0; Mode < 4; Mode++)
		{
			CUIRect ModeButton;
			ModeRow.VSplitLeft(ModeWidth, &ModeButton, &ModeRow);
			if(DoButton_Menu(&s_aRainbowModeButtons[Mode], apModeNames[Mode], g_Config.m_EcRainbowMode == Mode + 1, &ModeButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				g_Config.m_EcRainbowMode = Mode + 1;
		}
	}
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcRainbowSpeed, &g_Config.m_EcRainbowSpeed, &Slider, "Скорость", 0, 200, &CUi::ms_LinearScrollbarScale, 0);

	Column = DrawCard(VisualCard, "Визуал");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcVisualRemoveHammerEffect, "Убрать эффект хаммера", &g_Config.m_EcVisualRemoveHammerEffect, &Column, 20.0f);

	Column = DrawCard(EdgeCard, "Edge Info");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcEdgeInfoCords, "Показывать координаты у края", &g_Config.m_EcEdgeInfoCords, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcEdgeInfoJump, "Показывать информацию о прыжке", &g_Config.m_EcEdgeInfoJump, &Column, 20.0f);
	{
		static CButtonContainer s_EdgeInfoButton;
		static CButtonContainer s_EdgeInfoClearButton;
		static const char *s_pEdgeInfoCommand = "ec_toggle_edge_info";

		int BoundKey = KEY_UNKNOWN;
		for(int Key = KEY_FIRST; Key < KEY_LAST; Key++)
		{
			const char *pBind = GameClient()->m_Binds.Get(Key, KeyModifier::NONE);
			if(pBind != nullptr && str_comp(pBind, s_pEdgeInfoCommand) == 0)
			{
				BoundKey = Key;
				break;
			}
		}

		CUIRect BindRow;
		Column.HSplitTop(20.0f, &BindRow, &Column);
		const CKeyBinder::CKeyReaderResult Result = GameClient()->m_KeyBinder.DoKeyReader(&s_EdgeInfoButton, &s_EdgeInfoClearButton, &BindRow, CBindSlot(BoundKey, KeyModifier::NONE), false);
		if(!Result.m_Aborted && Result.m_Bind.m_Key != KEY_UNKNOWN && Result.m_Bind.m_Key != BoundKey)
			GameClient()->m_Binds.Bind(Result.m_Bind.m_Key, s_pEdgeInfoCommand);
	}
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcEdgeInfoPosX, &g_Config.m_EcEdgeInfoPosX, &Slider, "Позиция по горизонтали", 0, 100, &CUi::ms_LinearScrollbarScale, 0);
	Ui()->DoLabel(&Column, "панель появляется внизу по центру", 9.0f, TEXTALIGN_ML);

	Column = DrawCard(GradientCard, "Градиент");
	if(DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcGradientEnabled, "Включить градиент", &g_Config.m_EcGradientEnabled, &Column, 20.0f))
	{
	}
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcGradientNames, "Градиент ников", &g_Config.m_EcGradientNames, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcGradientClans, "Градиент кланов", &g_Config.m_EcGradientClans, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcGradientSkin, "Градиент скина", &g_Config.m_EcGradientSkin, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcGradientEverything, "Градиент всего", &g_Config.m_EcGradientEverything, &Column, 20.0f);
	CUIRect GradientSlider;
	Column.HSplitTop(20.0f, &GradientSlider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcGradientSpeed, &g_Config.m_EcGradientSpeed, &GradientSlider, "Скорость:", 0, 100, &CUi::ms_LinearScrollbarScale, 0);

	{
		static CButtonContainer s_aGradientModeButtons[3];
		CUIRect ModeRow;
		Column.HSplitTop(20.0f, &ModeRow, &Column);
		const char *apModeNames[3] = {"Скин", "Свой", "Радуга"};
		const float ModeWidth = ModeRow.w / 3.0f;
		for(int Mode = 0; Mode < 3; Mode++)
		{
			CUIRect ModeButton;
			ModeRow.VSplitLeft(ModeWidth, &ModeButton, &ModeRow);
			if(DoButton_Menu(&s_aGradientModeButtons[Mode], apModeNames[Mode], g_Config.m_EcGradientMode == Mode, &ModeButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				g_Config.m_EcGradientMode = Mode;
		}

		static CButtonContainer s_aGradientApplyButtons[3];
		CUIRect ApplyRow;
		Column.HSplitTop(4.0f, nullptr, &Column);
		Column.HSplitTop(20.0f, &ApplyRow, &Column);
		const char *apApplyNames[3] = {"Свои", "Другие", "Все"};
		const float ApplyWidth = ApplyRow.w / 3.0f;
		for(int Apply = 0; Apply < 3; Apply++)
		{
			CUIRect ApplyButton;
			ApplyRow.VSplitLeft(ApplyWidth, &ApplyButton, &ApplyRow);
			if(DoButton_Menu(&s_aGradientApplyButtons[Apply], apApplyNames[Apply], g_Config.m_EcGradientApply == Apply, &ApplyButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				g_Config.m_EcGradientApply = Apply;
		}
	}

		Column = DrawCard(TrailCard, "Трейл");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcTeeTrail, "Включить трейл", &g_Config.m_EcTeeTrail, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcTeeTrailOthers, "Трейл других игроков", &g_Config.m_EcTeeTrailOthers, &Column, 20.0f);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcTeeTrailWidth, &g_Config.m_EcTeeTrailWidth, &Slider, "Ширина (0 = линия)", 0, 20, &CUi::ms_LinearScrollbarScale, 0);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcTeeTrailLength, &g_Config.m_EcTeeTrailLength, &Slider, "Длина", 5, 200, &CUi::ms_LinearScrollbarScale, 0);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcTeeTrailAlpha, &g_Config.m_EcTeeTrailAlpha, &Slider, "Прозрачность", 1, 100, &CUi::ms_LinearScrollbarScale, 0);
	{
		CUIRect ColorRow, ColorSquare;
		Column.HSplitTop(20.0f, &ColorRow, &Column);
		ColorRow.VSplitRight(24.0f, &ColorRow, &ColorSquare);
		ColorSquare.Margin(2.0f, &ColorSquare);
		Ui()->DoLabel(&ColorRow, "Цвет:", 14.0f, TEXTALIGN_ML);
		DoButton_ColorPicker(&ColorSquare, &g_Config.m_EcTeeTrailColor, false);
	}
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcTeeTrailTaper, "Затухание ширины", &g_Config.m_EcTeeTrailTaper, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcTeeTrailFade, "Затухание прозрачности", &g_Config.m_EcTeeTrailFade, &Column, 20.0f);
	{
		static CButtonContainer s_aTrailColorModeButtons[4];
		CUIRect ModeRow;
		Column.HSplitTop(20.0f, &ModeRow, &Column);
		const char *apModeNames[4] = {"Цвет", "Игрок", "Радуга", "Скорость"};
		const float ModeWidth = ModeRow.w / 4.0f;
		for(int Mode = 0; Mode < 4; Mode++)
		{
			CUIRect ModeButton;
			ModeRow.VSplitLeft(ModeWidth, &ModeButton, &ModeRow);
			if(DoButton_Menu(&s_aTrailColorModeButtons[Mode], apModeNames[Mode], g_Config.m_EcTeeTrailColorMode == Mode + 1, &ModeButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				g_Config.m_EcTeeTrailColorMode = Mode + 1;
		}
	}

	Column = DrawCard(BubbleCard, "Пузыри чата");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcChatBubbles, "Пузыри над игроками", &g_Config.m_EcChatBubbles, &Column, 20.0f);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcChatBubbleSize, &g_Config.m_EcChatBubbleSize, &Slider, "Размер", 15, 30, &CUi::ms_LinearScrollbarScale, 0);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcChatBubbleShowTime, &g_Config.m_EcChatBubbleShowTime, &Slider, "Время показа", 200, 1000, &CUi::ms_LinearScrollbarScale, 0);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcChatBubbleFadeIn, &g_Config.m_EcChatBubbleFadeIn, &Slider, "Появление", 15, 100, &CUi::ms_LinearScrollbarScale, 0);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcChatBubbleFadeOut, &g_Config.m_EcChatBubbleFadeOut, &Slider, "Затухание", 15, 100, &CUi::ms_LinearScrollbarScale, 0);

	Column = DrawCard(FrozenCard, "Замороженные");
	{
		static CButtonContainer s_aFrozenTextButtons[3];
		CUIRect ModeRow;
		Column.HSplitTop(20.0f, &ModeRow, &Column);
		const char *apModeNames[3] = {"Выкл", "Живые", "Замороженные"};
		const float ModeWidth = ModeRow.w / 3.0f;
		for(int Mode = 0; Mode < 3; Mode++)
		{
			CUIRect ModeButton;
			ModeRow.VSplitLeft(ModeWidth, &ModeButton, &ModeRow);
			if(DoButton_Menu(&s_aFrozenTextButtons[Mode], apModeNames[Mode], g_Config.m_EcFrozenTeesText == Mode, &ModeButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				g_Config.m_EcFrozenTeesText = Mode;
		}
	}
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFrozenTeesHud, "Панель замороженных ти", &g_Config.m_EcFrozenTeesHud, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFrozenHudSkins, "Скины вместо ниндзя", &g_Config.m_EcFrozenHudSkins, &Column, 20.0f);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcFrozenTeesSize, &g_Config.m_EcFrozenTeesSize, &Slider, "Размер ти", 8, 20, &CUi::ms_LinearScrollbarScale, 0);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcFrozenMaxRows, &g_Config.m_EcFrozenMaxRows, &Slider, "Строк", 1, 6, &CUi::ms_LinearScrollbarScale, 0);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFrozenTeesOnlyInTeam, "Только в команде", &g_Config.m_EcFrozenTeesOnlyInTeam, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcFrozenHudUseWarlist, "Фильтр по варлист-группам", &g_Config.m_EcFrozenHudUseWarlist, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcLastNotify, "Оповещать «последний живой»", &g_Config.m_EcLastNotify, &Column, 20.0f);
	if(g_Config.m_EcLastNotify)
	{
		CUIRect NotifyEdit, NotifyColorRow, NotifyColorSquare;
		Column.HSplitTop(20.0f, &NotifyEdit, &Column);
		static CLineInput s_LastNotifyInput(g_Config.m_EcLastNotifyText, sizeof(g_Config.m_EcLastNotifyText));
		Ui()->DoEditBox(&s_LastNotifyInput, &NotifyEdit, 14.0f);
		Column.HSplitTop(20.0f, &NotifyColorRow, &Column);
		NotifyColorRow.VSplitRight(24.0f, &NotifyColorRow, &NotifyColorSquare);
		NotifyColorSquare.Margin(2.0f, &NotifyColorSquare);
		Ui()->DoLabel(&NotifyColorRow, "Цвет:", 14.0f, TEXTALIGN_ML);
		DoButton_ColorPicker(&NotifyColorSquare, &g_Config.m_EcLastNotifyColor, false);
	}

	Column = DrawCard(SharedGunpacksCard, "Общие ганпаки");
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSharedGunpacks, "Включить общие ганпаки", &g_Config.m_EcSharedGunpacks, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSharedGunpacksUpload, "Отправлять свой ганпак", &g_Config.m_EcSharedGunpacksUpload, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSharedGunpacksOthers, "Показывать чужие ганпаки", &g_Config.m_EcSharedGunpacksOthers, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSharedGunpacksHook, "Применять к хуку", &g_Config.m_EcSharedGunpacksHook, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSharedGunpacksEmoticons, "Показывать эмоции", &g_Config.m_EcSharedGunpacksEmoticons, &Column, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSharedGunpacksParticles, "Показывать частицы", &g_Config.m_EcSharedGunpacksParticles, &Column, 20.0f);
	Column.HSplitTop(20.0f, &Slider, &Column);
	Ui()->DoScrollbarOption(&g_Config.m_EcSharedGunpacksMaxCacheMb, &g_Config.m_EcSharedGunpacksMaxCacheMb, &Slider, "Кэш (МБ)", 8, 512, &CUi::ms_LinearScrollbarScale, 0);
	{
		CUIRect BtnRow, SyncBtn, ClearBtn;
		Column.HSplitTop(20.0f, &BtnRow, &Column);
		BtnRow.VSplitMid(&SyncBtn, &ClearBtn, 6.0f);
		static CButtonContainer s_SyncBtn;
		static CButtonContainer s_ClearBtn;
		if(DoButton_Menu(&s_SyncBtn, "Синхронизировать", 0, &SyncBtn, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
			GameClient()->m_SharedGunpacks.ForceSync();
		if(DoButton_Menu(&s_ClearBtn, "Очистить кэш", 0, &ClearBtn, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
			GameClient()->m_SharedGunpacks.ClearCache();
	}
	{
		CUIRect StatusRow;
		Column.HSplitTop(20.0f, &StatusRow, &Column);
		char aStatus[128];
		GameClient()->m_SharedGunpacks.StatusText(aStatus, sizeof(aStatus));
		Ui()->DoLabel(&StatusRow, aStatus, 12.0f, TEXTALIGN_ML);
	}

	const float UsedHeight = std::max(PageView.h - LeftColumn.h, PageView.h - RightColumn.h);
	CUIRect ContentRect = {PageView.x, ContentTop, PageView.w, UsedHeight};
	s_ScrollRegion.AddRect(ContentRect);
	s_ScrollRegion.End();
}

void CMenus::RenderSettingsDOClient(CUIRect MainView)
{
	static int s_SubTab = 0;

	CUIRect TabBar, Content;
	MainView.HSplitTop(20.0f, &TabBar, &Content);
	const float SubTabWidth = TabBar.w / 3.0f;
	static int64_t s_SubTabAnimStart = 0;
	static CButtonContainer s_aSubTabButtons[3];
	const char *apSubTabNames[3] = {"Настройки", "Визуал", "Список войн"};
	// DOClient: the subtab buttons drop in from above only when this
	// settings tab is entered, not on every inner subtab switch.
	static int64_t s_PageEnterTime = 0;
	static int64_t s_LastCallTime = 0;
	const int64_t Now = time();
	if(s_LastCallTime == 0) // first entry after launch only; no replays afterwards
	{
		s_PageEnterTime = Now;
		s_SubTabAnimStart = Now; // entry: replay the same full animation as on first entry
	}
	s_LastCallTime = Now;
	const bool BtnAnimations = g_Config.m_EcUiAnimations && g_Config.m_EcMenuAnimation;
	const float BtnAge = (Now - s_PageEnterTime) / (float)time_freq();
	const float BtnProgress = std::clamp(BtnAge / 0.45f, 0.0f, 1.0f);
	const float BtnInv = 1.0f - BtnProgress;
	const float BtnEased = 1.0f - BtnInv * BtnInv * BtnInv;
	const float BtnShift = (BtnAnimations && BtnAge < 0.45f) ? (1.0f - BtnEased) * 64.0f : 0.0f;
	CUIRect BtnClip = TabBar;
	BtnClip.y -= 64.0f;
	BtnClip.h += 64.0f;
	Ui()->ClipEnable(&BtnClip);
	for(int Tab = 0; Tab < 3; Tab++)
	{
		CUIRect Button;
		TabBar.VSplitLeft(SubTabWidth, &Button, &TabBar);
		if(BtnShift > 0.0f)
			Button.y -= BtnShift;
		const int Corners = Tab == 0 ? IGraphics::CORNER_L : Tab == 2 ? IGraphics::CORNER_R : IGraphics::CORNER_NONE;
		if(DoButton_MenuTab(&s_aSubTabButtons[Tab], apSubTabNames[Tab], s_SubTab == Tab, &Button, Corners, nullptr, nullptr, nullptr, nullptr, 4.0f))
			s_SubTab = Tab;
	}

	Ui()->ClipDisable();

	Content.HSplitTop(18.0f, nullptr, &Content);

	static int s_LastSubTab = 0; // init to current subtab: no content slide on first entry, only the buttons drop
	if(s_LastSubTab != s_SubTab)
	{
		s_LastSubTab = s_SubTab;
		s_SubTabAnimStart = time();
	}

	auto RenderSubTab = [&](const CUIRect &View) {
		if(s_SubTab == 0)
			RenderDOClientSettings(View);
		else if(s_SubTab == 1)
			RenderDOClientVisual(View);
		else
			RenderDOClientWarList(View);
	};

	const bool Animations = g_Config.m_EcUiAnimations && g_Config.m_EcMenuAnimation;
	const float Age = s_SubTabAnimStart != 0 ? (time() - s_SubTabAnimStart) / (float)time_freq() : 1.0f;
	if(Animations && s_SubTabAnimStart != 0 && Age < 0.45f)
	{
		const float Progress = std::clamp(Age / 0.45f, 0.0f, 1.0f);
		const float Inv = 1.0f - Progress;
		const float Eased = 1.0f - Inv * Inv * Inv;
		const CUIRect Panel = Content;
		Ui()->ClipEnable(&Panel);

		// DOClient: every subtab content drops in from above into place.
		const float ShiftV = (1.0f - Eased) * Content.h;
		CUIRect View = Content;
		View.y -= ShiftV;
		RenderSubTab(View);
		Ui()->ClipDisable();
	}
	else
	{
		RenderSubTab(Content);
	}
}

void CMenus::RenderDOClientWarList(CUIRect MainView)
{
	CWarList *pWarList = &GameClient()->m_WarList;
	if(pWarList->m_vTypes.empty())
	{
		Ui()->DoLabel(&MainView, "Список войн недоступен", 16.0f, TEXTALIGN_MC);
		return;
	}

	static CLineInputBuffered<64> s_NameInput;
	static CLineInputBuffered<32> s_ClanInput;
	static CLineInputBuffered<128> s_ReasonInput;
	static int s_SelectedType = 1;
	static int s_SelectedEntry = -1;
	static int s_SelectedGroup = 1;
	static CUi::SDropDownState s_TypeDropDownState;

	CUIRect Left, Middle, Right;
	MainView.VSplitLeft(MainView.w * 0.40f, &Left, &Middle);
	Middle.VSplitLeft(8.0f, nullptr, &Middle);
	Middle.VSplitLeft(MainView.w * 0.33f, &Middle, &Right);
	Right.VSplitLeft(8.0f, &Right, &Right);

	// ***** Left: entries ***** //
	{
		CUIRect Header;
		Left.HSplitTop(24.0f, &Header, &Left);
		Ui()->DoLabel(&Header, "Игроки и кланы", 16.0f, TEXTALIGN_ML);
		Left.HSplitTop(4.0f, nullptr, &Left);

		static CListBox s_ListBox;
		s_ListBox.DoStart(20.0f, pWarList->m_vEntries.size(), 1, 3, s_SelectedEntry, &Left, true);
		for(size_t i = 0; i < pWarList->m_vEntries.size(); i++)
		{
			CWarListEntry &Entry = pWarList->m_vEntries[i];
			char aText[128];
			if(Entry.m_aName[0] != '\0')
				str_format(aText, sizeof(aText), "%s", Entry.m_aName);
			else
				str_format(aText, sizeof(aText), "clan %s", Entry.m_aClan);

			const CListboxItem Item = s_ListBox.DoNextItem(&Entry, s_SelectedEntry == (int)i);
			if(!Item.m_Visible)
				continue;

			CUIRect Label, DeleteButton;
			Item.m_Rect.VSplitRight(20.0f, &Label, &DeleteButton);

			const ColorRGBA Color = (Entry.m_Type >= 0 && Entry.m_Type < (int)pWarList->m_vTypes.size()) ? pWarList->m_vTypes[Entry.m_Type].m_Color : ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
			TextRender()->TextColor(Color);
			Ui()->DoLabel(&Label, aText, 14.0f, TEXTALIGN_ML);
			TextRender()->TextColor(TextRender()->DefaultTextColor());

			static CButtonContainer s_aDeleteButtons[64];
			if(DoButton_Menu(&s_aDeleteButtons[i % 64], "x", 0, &DeleteButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 3.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.3f)))
			{
				pWarList->RemoveEntry((int)i);
				s_SelectedEntry = -1;
				break;
			}
		}
		s_SelectedEntry = s_ListBox.DoEnd();

	}

	// ***** Middle: editing ***** //
	{
		CUIRect Header, Row, Label;
		Middle.HSplitTop(24.0f, &Header, &Middle);
		Ui()->DoLabel(&Header, "Редактирование", 16.0f, TEXTALIGN_ML);
		Middle.HSplitTop(4.0f, nullptr, &Middle);

		Middle.HSplitTop(20.0f, &Row, &Middle);
		Row.VSplitLeft(50.0f, &Label, &Row);
		Ui()->DoLabel(&Label, "Имя:", 14.0f, TEXTALIGN_ML);
		Ui()->DoClearableEditBox(&s_NameInput, &Row, 14.0f);

		Middle.HSplitTop(4.0f, nullptr, &Middle);
		Middle.HSplitTop(20.0f, &Row, &Middle);
		Row.VSplitLeft(50.0f, &Label, &Row);
		Ui()->DoLabel(&Label, "Клан:", 14.0f, TEXTALIGN_ML);
		Ui()->DoClearableEditBox(&s_ClanInput, &Row, 14.0f);

		Middle.HSplitTop(4.0f, nullptr, &Middle);
		Middle.HSplitTop(20.0f, &Row, &Middle);
		Row.VSplitLeft(50.0f, &Label, &Row);
		Ui()->DoLabel(&Label, "Причина:", 14.0f, TEXTALIGN_ML);
		Ui()->DoClearableEditBox(&s_ReasonInput, &Row, 14.0f);

		Middle.HSplitTop(4.0f, nullptr, &Middle);
		Middle.HSplitTop(20.0f, &Row, &Middle);
		Row.VSplitLeft(50.0f, &Label, &Row);
		Ui()->DoLabel(&Label, "Группа:", 14.0f, TEXTALIGN_ML);

		static const char *s_apTypeNames[32];
		const int NumTypes = std::min<int>((int)pWarList->m_vTypes.size(), 32);
		for(int i = 0; i < NumTypes; i++)
			s_apTypeNames[i] = pWarList->m_vTypes[i].m_aName;
		const int NewType = Ui()->DoDropDown(&Row, s_SelectedType, s_apTypeNames, NumTypes, s_TypeDropDownState);
		if(NewType != s_SelectedType)
			s_SelectedType = NewType;

		Middle.HSplitTop(8.0f, nullptr, &Middle);
		CUIRect ButtonsRow;
		Middle.HSplitTop(22.0f, &ButtonsRow, &Middle);
		CUIRect AddNameButton, AddClanButton;
		ButtonsRow.VSplitLeft(ButtonsRow.w / 2.0f - 3.0f, &AddNameButton, nullptr);
		ButtonsRow.VSplitRight(ButtonsRow.w / 2.0f - 3.0f, nullptr, &AddClanButton);

		static CButtonContainer s_AddNameButton, s_AddClanButton, s_RemoveButton;
		const bool HasName = s_NameInput.GetString()[0] != '\0';
		const bool HasClan = s_ClanInput.GetString()[0] != '\0';
		const int Type = (s_SelectedType >= 0 && s_SelectedType < NumTypes) ? s_SelectedType : 1;

		if(DoButton_Menu(&s_AddNameButton, "Добавить игрока", HasName ? 0 : 2, &AddNameButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.3f)) && HasName)
		{
			pWarList->AddEntry(s_NameInput.GetString(), "", s_ReasonInput.GetString(), pWarList->m_vTypes[Type].m_aName);
			s_NameInput.Clear();
		}
		if(DoButton_Menu(&s_AddClanButton, "Добавить клан", HasClan ? 0 : 2, &AddClanButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.3f)) && HasClan)
		{
			pWarList->AddEntry("", s_ClanInput.GetString(), s_ReasonInput.GetString(), pWarList->m_vTypes[Type].m_aName);
			s_ClanInput.Clear();
		}

		Middle.HSplitTop(8.0f, nullptr, &Middle);
		CUIRect RemoveRow;
		Middle.HSplitTop(22.0f, &RemoveRow, &Middle);
		if(DoButton_Menu(&s_RemoveButton, "Удалить выбранное", s_SelectedEntry < 0 ? 2 : 0, &RemoveRow, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.4f, 0.0f, 0.0f, 0.3f)) && s_SelectedEntry >= 0)
		{
			pWarList->RemoveEntry(s_SelectedEntry);
			s_SelectedEntry = -1;
		}
	}

	// ***** Right: groups ***** //
	{
		CUIRect Header;
		Right.HSplitTop(24.0f, &Header, &Right);
		Ui()->DoLabel(&Header, "Группы", 16.0f, TEXTALIGN_ML);
		Right.HSplitTop(4.0f, nullptr, &Right);

		static CButtonContainer s_aGroupRows[16];
		for(int i = 0; i < (int)pWarList->m_vTypes.size(); i++)
		{
			CUIRect Row, Label, Swatch, DeleteButton, FrozenButton, ColorSquare;
			Right.HSplitTop(22.0f, &Row, &Right);
			Row.VSplitRight(20.0f, &Row, &DeleteButton);
			Row.VSplitRight(24.0f, &Row, &FrozenButton);
			Row.VSplitRight(26.0f, &Label, &Swatch);

			if(Ui()->DoButtonLogic(&s_aGroupRows[i % 16], s_SelectedGroup == i, &Row, BUTTONFLAG_LEFT))
				s_SelectedGroup = i;
			if(s_SelectedGroup == i)
				Row.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.12f), IGraphics::CORNER_ALL, 4.0f);

			// text first, then the color square
			CUIRect LabelRect = Label;
			LabelRect.VMargin(4.0f, &LabelRect);
			Ui()->DoLabel(&LabelRect, pWarList->m_vTypes[i].m_aName, 14.0f, TEXTALIGN_ML);

			ColorSquare = Swatch;
			ColorSquare.Margin(2.0f, &ColorSquare);
			ColorSquare.Draw(pWarList->m_vTypes[i].m_Color, IGraphics::CORNER_ALL, 4.0f);

			{
				static CButtonContainer s_aFrozenGroupButtons[16];
				const bool Marked = i < 31 && (g_Config.m_EcWarlistFrozenTeeFlags & (1 << i));
				if(DoButton_Menu(&s_aFrozenGroupButtons[i % 16], "F", Marked ? 1 : 0, &FrozenButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 3.0f, 0.0f, Marked ? ColorRGBA(0.35f, 0.65f, 1.0f, 0.45f) : ColorRGBA(0.0f, 0.0f, 0.0f, 0.3f)) && i < 31)
				{
					if(Marked)
						g_Config.m_EcWarlistFrozenTeeFlags &= ~(1 << i);
					else
						g_Config.m_EcWarlistFrozenTeeFlags |= (1 << i);
				}
				Ui()->DoToolTip(&FrozenButton, &FrozenButton, "Показывать группу в Frozen HUD");
			}

			if(pWarList->m_vTypes[i].m_Removable)
			{
				static CButtonContainer s_aGroupDeleteButtons[16];
				if(DoButton_Menu(&s_aGroupDeleteButtons[i % 16], "x", 0, &DeleteButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 3.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.3f)))
					pWarList->RemoveType(i);
			}
		}

		if(s_SelectedGroup >= 0 && s_SelectedGroup < (int)pWarList->m_vTypes.size())
		{
			Right.HSplitTop(8.0f, nullptr, &Right);
			CUIRect PickerRow, PickerSquare, PickerLabel;
			Right.HSplitTop(24.0f, &PickerRow, &Right);
			PickerRow.VSplitLeft(48.0f, &PickerSquare, &PickerRow);
			unsigned HslaColor = color_cast<ColorHSLA>(pWarList->m_vTypes[s_SelectedGroup].m_Color).Pack(false);
			const ColorHSLA Picked = DoButton_ColorPicker(&PickerSquare, &HslaColor, false);
			const ColorRGBA PickedColor = color_cast<ColorRGBA>(Picked);
			if(PickedColor != pWarList->m_vTypes[s_SelectedGroup].m_Color)
			{
				pWarList->SetTypeColor(s_SelectedGroup, PickedColor);
				if(!Ui()->IsPopupOpen())
					pWarList->Save();
			}
			PickerLabel = PickerRow;
			PickerLabel.x += 8.0f;
			Ui()->DoLabel(&PickerLabel, "Цвет выбранной группы", 14.0f, TEXTALIGN_ML);
		}

		Right.HSplitTop(14.0f, nullptr, &Right);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListColorsTab, "Цвета в табло", &g_Config.m_EcWarListColorsTab, &Right, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListColorsSpectator, "Цвета в наблюдателях", &g_Config.m_EcWarListColorsSpectator, &Right, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListColorsNamePlates, "Цвета в нейм-плейтах", &g_Config.m_EcWarListColorsNamePlates, &Right, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListColorsChat, "Цвета в чате", &g_Config.m_EcWarListColorsChat, &Right, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListShowReason, "Показывать причины", &g_Config.m_EcWarListShowReason, &Right, 20.0f);
		{
			CUIRect PrefixRow, PrefixLabel;
			Right.HSplitTop(20.0f, &PrefixRow, &Right);
			PrefixRow.VSplitLeft(70.0f, &PrefixLabel, &PrefixRow);
			Ui()->DoLabel(&PrefixLabel, "Префикс:", 14.0f, TEXTALIGN_ML);
			static CLineInput s_WarListPrefixInput(g_Config.m_EcWarListPrefix, sizeof(g_Config.m_EcWarListPrefix));
			Ui()->DoEditBox(&s_WarListPrefixInput, &PrefixRow, 14.0f);
		}
			{
				static int FrozenFlag = 0;
				FrozenFlag = 0;
				if(s_SelectedGroup >= 0 && s_SelectedGroup < 31 && (g_Config.m_EcWarlistFrozenTeeFlags & (1 << s_SelectedGroup)))
					FrozenFlag = 1;
				if(DoButton_CheckBoxAutoVMarginAndSet(&FrozenFlag, "Группа в замороженных (HUD)", &FrozenFlag, &Right, 20.0f) && s_SelectedGroup >= 0 && s_SelectedGroup < 31)
				{
					if(FrozenFlag)
						g_Config.m_EcWarlistFrozenTeeFlags |= (1 << s_SelectedGroup);
					else
						g_Config.m_EcWarlistFrozenTeeFlags &= ~(1 << s_SelectedGroup);
				}
			}
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListChatPrefix, "Префикс в чате", &g_Config.m_EcWarListChatPrefix, &Right, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcWarListPrefixesServerInfo, "Префикс в браузере", &g_Config.m_EcWarListPrefixesServerInfo, &Right, 20.0f);
		DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_EcSpecMenuPrefixes, "Префикс в спектаторе", &g_Config.m_EcSpecMenuPrefixes, &Right, 20.0f);
		}
	}
