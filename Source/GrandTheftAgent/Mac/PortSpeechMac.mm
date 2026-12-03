#include "../PortSpeech.h"
#include "../PortText.h"
#include "Mac/MacSystemIncludes.h"
#import <AVFoundation/AVFoundation.h>

// Speech uses the installed system voice. No dialogue recordings leave the app.
@interface PortSpeechObserver : NSObject <AVSpeechSynthesizerDelegate>
@end
@implementation PortSpeechObserver
- (void)speechSynthesizer:(AVSpeechSynthesizer *)synth didStartSpeechUtterance:(AVSpeechUtterance *)utterance
{
    UE_LOG(LogTemp, Display, TEXT("PORT speech started, locale=%s"),
           UTF8_TO_TCHAR([utterance.voice.language UTF8String]));
}
@end
namespace
{
AVSpeechSynthesizer *Synth;
PortSpeechObserver *Observer;
} // namespace
void PortSpeech::Speak(const TCHAR *Who, const FString &Words, bool bOnlyIfSpeaking)
{
    if (FParse::Param(FCommandLine::Get(), TEXT("nosound")))
        return;
    NSString *Line = [NSString stringWithUTF8String:TCHAR_TO_UTF8(*Words)];
    NSString *Language = PortText::IsPolish() ? @"pl-PL" : @"en-US";
    float Pitch = FCString::Strcmp(Who, TEXT("KORDA")) == 0 ? .79f
                  : FCString::Strcmp(Who, TEXT("ALA")) == 0 ? .91f
                                                            : 1.03f;
    dispatch_async(dispatch_get_main_queue(), ^{
      if (bOnlyIfSpeaking && !Synth.isSpeaking)
          return;
      [Synth stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
      AVSpeechSynthesisVoice *Voice = [AVSpeechSynthesisVoice voiceWithLanguage:Language];
      if (!Voice)
          return;
      if (!Synth)
      {
          Synth = [[AVSpeechSynthesizer alloc] init];
          Observer = [[PortSpeechObserver alloc] init];
          Synth.delegate = Observer;
      }
      AVSpeechUtterance *Speech = [AVSpeechUtterance speechUtteranceWithString:Line];
      Speech.voice = Voice;
      Speech.pitchMultiplier = Pitch;
      Speech.rate = AVSpeechUtteranceDefaultSpeechRate * .96f;
      [Synth speakUtterance:Speech];
    });
}
void PortSpeech::Stop()
{
    dispatch_async(dispatch_get_main_queue(), ^{
      [Synth stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
    });
}
