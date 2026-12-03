#include "PortSpeech.h"
#if !PLATFORM_MAC
void PortSpeech::Speak(const TCHAR *, const TCHAR *)
{
}
void PortSpeech::Stop()
{
}
#endif
