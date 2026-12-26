# Elwro 800 Junior: historia

[In English](HISTORY.md) · [Powrót do README](../README.pl.md)

Na Elwro 800 Junior wielu polskich uczniów końca lat 80. i początku 90. pierwszy raz zetknęło się z informatyką. Komputer
zaprojektowano na Politechnice Poznańskiej, a produkowały go zakłady Elwro we Wrocławiu. Głównym źródłem tej strony jest artykuł
dwóch konstruktorów: Wojciecha Cellarego i Pawła Krysztofiaka [1]. Tam, gdzie źródła się różnią, podajemy obie wersje.

## Dlaczego powstał

W pierwszej połowie lat 80. ZX Spectrum był pierwszym komputerem, który trafił do wielu polskich domów, choć według
czarnorynkowego kursu kosztował mniej więcej roczne zarobki [1]. Kupowały go też szkoły i powstawały dla niego polskie programy
edukacyjne. W połowie dekady ministerstwo ogłosiło konkurs na polski komputer szkolny. Miał on:

- wykonywać programy napisane dla ZX Spectrum,
- pracować z dyskowym systemem operacyjnym (najpopularniejszy był wtedy CP/M),
- obsługiwać polskie litery,
- nadawać się do masowej produkcji, z jak najmniejszą liczbą części kupowanych za dewizy.

Zgłosiło się kilka zespołów. Wygrał prototyp z Instytutu Automatyki Politechniki Poznańskiej.

## Ludzie

Zespołem kierowali Wojciech Cellary i Paweł Krysztofiak. Wikipedia [2] wymienia także: Jana Węglarza, Jarogniewa Rykowskiego,
Jerzego Brzezińskiego, Tadeusza Morzego, Jerzego Kręglewskiego, Piotra Krzyżagórskiego, Waldemara Wieczerzyckiego, Michała Kabscha,
Marka Lameckiego i Bronisława Bilewskiego. Opis techniczny z 1988 roku opracowali Marek Lamecki, Paweł Krysztofiak
i Konstanty Szczesny [3].

## Pomysł: cała pracownia zamiast pojedynczego komputera

Typowy zestaw to jeden **komputer nauczycielski** ze stacją dysków i drukarką oraz od 7 do 10 **komputerów uczniowskich** bez
stacji. Łączyła je sieć **JUNET** (Junior Network). Komputery uczniowskie wczytywały system z dysków nauczyciela i korzystały
z nich jak z własnych dysków A: i B:. Konstruktorzy zwracają uwagę, że dziś nazwalibyśmy to architekturą klient-serwer.

Powodem były koszty: stacje dyskietek były drogie i trudno dostępne, a układ sterownika trzeba było kupować za dewizy. Jeden
sterownik i dwie stacje wystarczały dla całej klasy.

Nauczyciel mógł wysyłać programy i komunikaty do jednego ucznia, do grupy albo do wszystkich, blokować dostęp do sieci
i obejrzeć ekran ucznia na swoim monitorze.

## Sprzęt

- **Procesor:** U880D, odpowiednik Z80 z NRD. Pamięci pochodziły z ZSRR, a pozostałe części z Polski i innych krajów RWPG.
- **Bez układu ULA:** specjalizowany układ Sinclaira był niedostępny, więc jego pracę wykonują zwykłe układy logiczne.
- **Obudowa:** pochodzi z *Elwirki*, zabawkowych organków elektronicznych Elwro. Do każdego komputera dołączano nawet drucianą
  podpórkę do nut, bo nikt nie wykreślił jej ze spisu części [1].
- **Stacje dysków:** pierwsze serie miały słabe węgierskie napędy 160 KB, zastąpione później bułgarskimi 360 KB [1]. Wersja 800-3
  używa dyskietek 720 KB [2], tak samo jak ten rdzeń.

## Oprogramowanie

Po włączeniu Junior startuje w BASIC-u i zachowuje się jak ZX Spectrum. Kombinacja klawiszy uruchamia **CP/J** (Control Program for
Junior), system zgodny z CP/M z wbudowaną obsługą sieci. Zespół z Poznania napisał też polską wersję języka Logo. Były częściowo
spolszczone wersje programów WordStar, SuperCalc i dBase oraz kompilatory Pascala, Prologu i C [1].

Elwro dołączało około dziesięciu podręczników, a Wydawnictwa Naukowo-Techniczne wydały cztery książki zespołu projektowego. Książka
o CP/J była prawdopodobnie pierwszą w Polsce złożoną na komputerze [1].

## Produkcja i szkoły

| Data | Wydarzenie |
|---|---|
| 1986 | pierwszy pokaz na Międzynarodowych Targach Poznańskich |
| 1987 | pierwsze komputery trafiają do szkół [1]; inne źródło podaje, że już w 1986 roku przekazano 4,5 tysiąca [2] |
| styczeń 1988 | Elwro wydaje opis techniczny [3] |
| 27 marca 1991 | raport Najwyższej Izby Kontroli, za którym podaje się liczbę 13 696 wyprodukowanych komputerów [2] |
| 1993 | Juniory to nadal około jednej trzeciej komputerów w polskich szkołach [1]; Elwro zostaje sprzedane firmie Siemens |

Planowano nawet 30 tysięcy sztuk rocznie, ale nigdy tego nie osiągnięto. Konstruktorzy piszą tylko, że powstało ponad 10 tysięcy,
a mniej niż 20 tysięcy sztuk, co zgadza się z liczbą NIK. Nowe Juniory trafiły do prawie dwóch tysięcy szkół i uczelni. Konstruktorzy szacują, że
korzystało z nich około miliona uczniów.

Początki były trudne. W pierwszych partiach zdarzały się wadliwe płytki, podstawki i stacje, na instalację czekało się tygodniami,
a do zakłócenia sieci wystarczyły dwa komputery o tym samym numerze. Z czasem Juniory stały się zwykłą częścią szkolnego życia.

## Wersje

| Wersja | Uwagi |
|---|---|
| Elwro 800 Junior | pierwsza wersja |
| Elwro 800-2 Junior | poprawiona płyta |
| Elwro 800-3 Junior | ostatnia seria; **ten rdzeń pokazuje jej ekran startowy i odtwarza płytę rev. C** |
| Elwro 804 Junior PC | dla użytkowników domowych, ze stacją 3,5"; nie weszła do masowej produkcji, powstało prawdopodobnie najwyżej około 150 sztuk [2] |

Powstała też karta JunServ, dzięki której siecią Juniorów mógł zarządzać komputer IBM PC. Ona również nie trafiła do masowej
produkcji [1]. W tym rdzeniu taką samą rolę pełni program `junetd`.

Elwro 800 Junior nie jest zgodny z *Elwro 800*, komputerem przemysłowym o podobnej nazwie.

## Źródła

1. Wojciech Cellary, Paweł Krysztofiak, [Historia polskiego komputera edukacyjnego Elwro 800 Junior](https://www.kti.ue.poznan.pl/sites/default/files/W_Cellary_P_Krysztofiak_Junior_Computerworld_1_2016.pdf), Computerworld 1/2016
2. [Elwro 800 Junior](https://pl.wikipedia.org/wiki/Elwro_800_Junior), Wikipedia, odczyt 26 grudnia 2026
3. *Mikrokomputer Elwro 800 Junior. Opis techniczny*, tom I, Zakłady Elektroniczne Elwro, Wrocław, styczeń 1988
4. Więcej zdjęć i opisy złącz: [oldcomputer.info](https://oldcomputer.info/8bit/elwro800/index.htm)
