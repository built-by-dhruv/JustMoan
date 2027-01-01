#pragma once
#include <string_view>

// Everyday Roman Hindi has several accepted spellings. Prefer conversational
// forms for frequent words, then transliterate other words syllable by syllable.
namespace hindi {
using std::wstring;
using std::wstring_view;

inline wstring romanWord(wstring_view word) {
    static constexpr std::pair<wstring_view, wstring_view> common[] = {
        {L"मुझे",L"mujhe"}, {L"मुझसे",L"mujhse"}, {L"स्कूल",L"school"},
        {L"जाना",L"jaana"}, {L"है",L"hai"}, {L"हैं",L"hain"}, {L"हूँ",L"hoon"},
        {L"हूं",L"hoon"}, {L"मैं",L"main"}, {L"में",L"mein"}, {L"नहीं",L"nahi"},
        {L"क्या",L"kya"}, {L"क्यों",L"kyun"}, {L"चाहिए",L"chahiye"},
        {L"और",L"aur"}, {L"बहुत",L"bahut"}, {L"यह",L"yeh"}, {L"वह",L"woh"},
        {L"हिंदी",L"Hindi"}, {L"इंग्लिश",L"English"}, {L"अंग्रेज़ी",L"angrezi"},
        {L"ऑफिस",L"office"}, {L"फोन",L"phone"}, {L"फ़ोन",L"phone"},
        {L"मीटिंग",L"meeting"}, {L"काम",L"kaam"}, {L"आज",L"aaj"},
        {L"बात",L"baat"}, {L"साथ",L"saath"}, {L"रहा",L"raha"}, {L"रही",L"rahi"},
        {L"रहे",L"rahe"}, {L"अच्छा",L"achha"}, {L"ठीक",L"theek"}
    };
    for (auto [key,value] : common) if (key == word) return wstring(value);
    static constexpr const wchar_t* consonants[] = {
        L"k",L"kh",L"g",L"gh",L"ng",L"ch",L"chh",L"j",L"jh",L"ny",
        L"t",L"th",L"d",L"dh",L"n",L"t",L"th",L"d",L"dh",L"n",L"n",
        L"p",L"ph",L"b",L"bh",L"m",L"y",L"r",L"r",L"l",L"l",L"l",L"v",L"sh",L"sh",L"s",L"h"
    };
    static constexpr const wchar_t* dotted[] = {L"q",L"kh",L"gh",L"z",L"d",L"dh",L"f",L"y"};
    static constexpr wchar_t bases[] = L"कखगजडढफय";
    wstring out;
    for (size_t i=0; i<word.size(); ++i) {
        wchar_t c=word[i];
        bool consonant = c>=L'क' && c<=L'ह';
        bool extended = c>=L'क़' && c<=L'य़';
        if (consonant || extended) {
            auto sound = extended ? dotted[c-L'क़'] : consonants[c-L'क'];
            if (i+1<word.size() && word[i+1]==L'़') {
                auto pos = wstring_view(bases).find(c);
                if (pos!=wstring_view::npos) sound=dotted[pos];
                ++i;
            }
            out += sound;
            if (i+1<word.size()) {
                wchar_t next=word[i+1];
                if (next<L'ा' || next>L'्') out += L'a';
            }
        } else if (c>=L'०' && c<=L'९') out += wchar_t(L'0'+c-L'०');
        else switch (c) {
            case L'अ': out+=L"a"; break;
            case L'आ': case L'ा': out+=L"a"; break;
            case L'इ': case L'ि': case L'ई': case L'ी': out+=L"i"; break;
            case L'उ': case L'ु': out+=L"u"; break;
            case L'ऊ': case L'ू': out+=L"oo"; break;
            case L'ऋ': case L'ृ': out+=L"ri"; break;
            case L'ए': case L'े': case L'ॅ': case L'ऍ': out+=L"e"; break;
            case L'ऐ': case L'ै': out+=L"ai"; break;
            case L'ओ': case L'ो': case L'ॉ': case L'ऑ': out+=L"o"; break;
            case L'औ': case L'ौ': out+=L"au"; break;
            case L'ं': case L'ँ': out+=L"n"; break;
            case L'ः': out+=L"h"; break;
            case L'्': case L'़': break;
            case L'।': case L'॥': out+=L"."; break;
            case L'ॐ': out+=L"om"; break;
            default: out+=c;
        }
    }
    return out;
}

inline wstring romanize(wstring_view text, bool& sentenceStart) {
    wstring output;
    for (size_t i=0; i<text.size();) {
        size_t start=i;
        while (i<text.size() && text[i]>=0x0900 && text[i]<=0x097f &&
               text[i]!=L'।' && text[i]!=L'॥') ++i;
        if (i>start) {
            auto value=romanWord(text.substr(start,i-start));
            if (sentenceStart && !value.empty() && value[0]>=L'a' && value[0]<=L'z')
                value[0] -= L'a'-L'A';
            output+=value;
            sentenceStart=false;
        } else {
            wchar_t c=text[i++];
            if (c==L'।' || c==L'॥') c=L'.';
            output+=c;
            if (c==L'.' || c==L'?' || c==L'!') sentenceStart=true;
            else if (iswalnum(c)) sentenceStart=false;
        }
    }
    return output;
}
}
