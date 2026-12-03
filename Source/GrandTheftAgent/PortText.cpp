#include "PortText.h"
#include "Internationalization/Culture.h"
#include "Internationalization/PolyglotTextData.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "Misc/Paths.h"

void PortText::Register()
{
    LOCTABLE_FROMFILE_GAME("Port.Dialog", "Port.Dialog", "PortText/Dialog.csv");
    LOCTABLE_FROMFILE_GAME("Port.UI", "Port.UI", "PortText/UI.csv");
    LOCTABLE_FROMFILE_GAME("Port.Signs", "Port.Signs", "PortText/Signs.csv");

    LOCTABLE_FROMFILE_GAME("Port.Rehearsal", "Port.Rehearsal", "PortText/Rehearsal.csv");

    TArray<FPolyglotTextData> Translations;
    for (const FName TableId : {FName(TEXT("Port.Dialog")), FName(TEXT("Port.UI")), FName(TEXT("Port.Signs")), FName(TEXT("Port.Rehearsal"))})
    {
        const auto Table = FStringTableRegistry::Get().FindStringTable(TableId);
        const FString Namespace = Table->GetNamespace();
        Table->EnumerateSourceStrings([&](const FString& Key, const FString& English)
        {
            const FString Polish = Table->GetMetaData(Key, TEXT("pl"));
            if (!Polish.IsEmpty())
            {
                auto& Entry = Translations.Emplace_GetRef(ELocalizedTextSourceCategory::Game, Namespace, Key, English, TEXT("en"));
                Entry.AddLocalizedString(TEXT("pl"), Polish);
            }
            return true;
        });
    }

    auto& Localization = FTextLocalizationManager::Get();
    Localization.RegisterPolyglotTextData(Translations);
    if (!GIsEditor && !IsRunningCommandlet())
    {
        // The engine can select a fallback before the game module registers its translations.
        const FString Requested = Localization.GetRequestedLanguageName();
        const auto Culture = FInternationalization::Get().GetCulture(Requested);
        const bool WantsPolish = Culture.IsValid() && Culture->GetTwoLetterISOLanguageName() == TEXT("pl");
        UKismetInternationalizationLibrary::SetCurrentLanguage(WantsPolish ? TEXT("pl") : TEXT("en"));
        UE_LOG(LogTemp, Display, TEXT("PORT language=%s"), *UKismetInternationalizationLibrary::GetCurrentLanguage());
    }
}

FText PortText::Dialog(const TCHAR* Key)
{
    return FText::FromStringTable(TEXT("Port.Dialog"), Key);
}

FText PortText::UI(const TCHAR* Key)
{
    return FText::FromStringTable(TEXT("Port.UI"), Key);
}

bool PortText::IsPolish()
{
#if WITH_EDITOR
    if (GIsEditor)
    {
        const auto& Localization = FTextLocalizationManager::Get();
        return Localization.IsGameLocalizationPreviewEnabled() &&
               Localization.GetConfiguredGameLocalizationPreviewLanguage().StartsWith(TEXT("pl"));
    }
#endif
    return FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("pl");
}

void PortText::ToggleLanguage()
{
    const TCHAR* Language = IsPolish() ? TEXT("en") : TEXT("pl");
    auto& Localization = FTextLocalizationManager::Get();
#if WITH_EDITOR
    if (GIsEditor)
    {
        Localization.ConfigureGameLocalizationPreviewLanguage(Language);
        Localization.EnableGameLocalizationPreview(Language);
    }
    else
#endif
    {
        UKismetInternationalizationLibrary::SetCurrentLanguage(Language, true);
    }
    // The active subtitle can be spoken again on this same input event.
    Localization.WaitForAsyncTasks();
}
