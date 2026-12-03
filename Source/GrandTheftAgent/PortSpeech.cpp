#include "PortSpeech.h"
#if !PLATFORM_MAC
void PortSpeech::Speak(const TCHAR *, const FString &, bool)
{
}
void PortSpeech::Stop()
{
}
#endif
