#pragma once
#include "CoreMinimal.h"
namespace PortSpeech
{
void Speak(const TCHAR *Who, const FString &Words, bool bOnlyIfSpeaking = false);
void Stop();
} // namespace PortSpeech
