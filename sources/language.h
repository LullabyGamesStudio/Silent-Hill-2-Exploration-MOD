#pragma once

struct Translation { const wchar_t* fr; const wchar_t* en; };
static bool english = false;
static const wchar_t* tr(const wchar_t* fr, const wchar_t* en) {
    return english ? en : fr;
}

#ifdef EXPLORATION_INTEGRATION_TEST
static constexpr wchar_t preferenceKey[] = L"Software\\Lullaby Games Studio\\SH2 Exploration Test";
#else
static constexpr wchar_t preferenceKey[] = L"Software\\Lullaby Games Studio\\SH2 Exploration";
#endif
static bool savedEnglish() {
    wchar_t value[4]{};
    DWORD size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, preferenceKey, L"Language", RRF_RT_REG_SZ,
                        nullptr, value, &size) == ERROR_SUCCESS && wcscmp(value,L"en") == 0;
}
static bool saveLanguage() {
    const wchar_t* value = tr(L"fr", L"en");
    return RegSetKeyValueW(HKEY_CURRENT_USER, preferenceKey, L"Language", REG_SZ,
                           value, 3 * sizeof(wchar_t)) == ERROR_SUCCESS;
}

static constexpr Translation areaLabels[] = {
    {L"Toutes les zones", L"All areas"},
    {L"Belvédère et forêt", L"Observation Deck and forest"},
    {L"Rues de South Vale", L"South Vale streets"},
    {L"Bowling et Heaven’s Night", L"Bowling alley and Heaven’s Night"},
    {L"Hôpital Brookhaven", L"Brookhaven Hospital"},
    {L"Brookhaven altéré", L"Otherworld Brookhaven"},
    {L"Société historique", L"Historical Society"},
    {L"Prison Toluca", L"Toluca Prison"},
    {L"Labyrinthe", L"Labyrinth"},
    {L"Lac Toluca", L"Toluca Lake"},
    {L"Lakeview Hotel altéré", L"Otherworld Lakeview Hotel"},
    {L"Fins et scènes", L"Endings and scenes"},
};
static const wchar_t* englishGroup(const wchar_t* fr) {
    for (const auto& area : areaLabels) if (wcscmp(fr, area.fr) == 0) return area.en;
    return fr;
}
static const wchar_t* groupLabel(const wchar_t* fr) {
    return english ? englishGroup(fr) : fr;
}
