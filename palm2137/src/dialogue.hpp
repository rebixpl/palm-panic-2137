#pragma once
struct Speech { const char *who, *line; float duration; };
inline constexpr Speech speech[] = {
    {"JANEK", "Tu Janek z Corolli. Flaming zostawił słońce na tylnej kanapie. Dogonisz mnie w porcie?", 5.62f},
    {"IGA", "Masz słońce? To na lotnisko! Przed odlotem trzeba je zważyć jako bagaż podręczny.", 5.39f},
    {"KACPER", "Słońce waży dwa tryliony ton. Lecimy na własnych kołach. Wygraj finał, zanim włączą nocną taryfę!", 7.11f},
    {"KACPER", "Dobra, odbieram paczkę. Janek, czemu ona jest zawinięta w kebab?", 3.72f},
    {"JANEK", "Lot odwołany. Słońce miało w kieszeni ponad sto mililitrów lawy.", 4.74f},
    {"JANEK", "Uratowaliśmy miasto! A teraz kto mi zapłaci za czterdzieści osiem godzin postoju?", 5.67f},
    {"JANEK", "No pięknie. Wyprzedził mnie człowiek bez licencji na taksówkę.", 4.14f},
    {"KACPER", "Jak coś, to ja tu tylko sprawdzam hamulce. Z przodu.", 3.76f},
    {"IGA", "Tak się składa lusterka! Następnym razem spróbuj przyciskiem.", 4.18f},
    {"JANEK", "Włączam taryfę nocną! Teraz płacisz za każdy zakręt.", 3.86f},
    {"KACPER", "Ale bokiem! Moja kawa siedzi teraz w schowku.", 3.30f},
    {"IGA", "Gęsi na trasie! Kto im znowu dał pierwszeństwo?", 3.58f},
    {"JANEK", "Nie zdążyliśmy. Cofam licznik. Tylko nikomu nie mów.", 3.62f},
    {"KACPER", "Janek, twoja Corolla ma więcej naklejek niż koni mechanicznych.", 3.86f},
    {"JANEK", "Bo każda naklejka daje pięć koni, Kacper. To jest fizyka.", 4.23f},
    {"IGA", "Ostatnie okrążenie! Burmistrz już rozgrzewa pieczątkę.", 4.00f},
    {"IGA", "Janek, wiozę ci dobrą wiadomość. Słońce masz na kanapie. Zła jest taka, że zaczyna topić tapicerkę!", 6.64f},
    {"KACPER", "Daję ci nitro. Jak wyrwie fotel, to trzymaj się kierownicy!", 4.09f},
    {"IGA", "Masz immunitet. Do pierwszej kontroli, czyli jakieś osiem sekund.", 4.46f},
    {"JANEK", "Centrala, odbiór! Potrzebuję wsparcia. Kto jest wolny?", 3.72f},
};
