#pragma once
#include "act.h"
namespace phone {   // two of the phone's pages: the group chat, and everything about product
void drawTexts(int cur); int tips();
void openTrade(); void updateTrade(const Input &in, bool &close); void drawTrade();
}
