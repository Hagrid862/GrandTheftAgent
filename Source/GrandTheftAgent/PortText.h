#pragma once

#include "Internationalization/Text.h"

namespace PortText
{
void Register();
FText Dialog(const TCHAR* Key);
FText UI(const TCHAR* Key);
bool IsPolish();
void ToggleLanguage();
}
