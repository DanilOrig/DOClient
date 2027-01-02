#ifndef GAME_CLIENT_COMPONENTS_FROZENHUD_H
#define GAME_CLIENT_COMPONENTS_FROZENHUD_H

#include <game/client/component.h>

// DOClient: frozen tee HUD + frozen counter text + last-alive notify,
// ported from Entity Client (standalone component, no HUD layout system).
class CFrozenHud : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;
};

#endif
