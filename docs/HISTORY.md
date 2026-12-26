# Elwro 800 Junior: history

[Po polsku](HISTORY.pl.md) · [Back to the README](../README.md)

The Elwro 800 Junior was the computer on which many Polish pupils of the late 1980s and early 1990s first met computing. It was
designed at the Poznań University of Technology and made by the Elwro works in Wrocław. The main source for this page is an article
by two of its designers, Wojciech Cellary and Paweł Krysztofiak [1]. Where sources disagree, both versions are given.

## Why it was made

In the first half of the 1980s the ZX Spectrum was the first computer many Poles could own, although it cost about a year's
average pay at the black-market exchange rate [1]. Schools bought it too, and Polish teaching programs were written for it.
In the middle of the decade the ministry of education held a competition for a Polish school computer. It had to:

- run programs written for the ZX Spectrum,
- work with a disk operating system (CP/M was then the most popular one),
- support Polish letters,
- be suitable for mass production with as few parts bought for Western currency as possible.

Several teams entered. The winner was the prototype from the Institute of Automatic Control of the Poznań University of Technology.

## The people

The team was led by Wojciech Cellary and Paweł Krysztofiak. Wikipedia [2] also names Jan Węglarz, Jarogniew Rykowski,
Jerzy Brzeziński, Tadeusz Morzy, Jerzy Kręglewski, Piotr Krzyżagórski, Waldemar Wieczerzycki, Michał Kabsch, Marek Lamecki and
Bronisław Bilewski. The technical description of 1988 was prepared by Marek Lamecki, Paweł Krysztofiak and Konstanty Szczesny [3].

## The idea: a classroom, not a single computer

A typical set was one **teacher's computer** with floppy drives and a printer, and 7 to 10 **pupils' computers** without drives.
They were joined by the **JUNET** network (Junior Network). Pupils' machines loaded the system from the teacher's disks and
used them as their own drives A: and B:. The designers point out that today this would be called a client-server system.

The reason was cost: floppy drives were expensive and hard to get, and the disk controller chip had to be bought for Western
currency. One controller and two drives served a whole class.

The teacher could send programs and messages to one pupil, a group or everybody, block access to the network, and view a pupil's
screen on their own monitor.

## The hardware

- **Processor:** U880D, the East German equivalent of the Z80. The memory chips were Soviet, and the other parts came from Poland
  and other Comecon countries.
- **No ULA:** the custom Sinclair chip was not available, so its work was done by ordinary logic chips.
- **Case:** it came from the *Elwirka*, a toy electronic organ made by Elwro. Each computer was even delivered with the
  organ's bent-wire music stand, because nobody had removed it from the parts list [1].
- **Drives:** the first series had Hungarian 160 KB drives of poor quality, later replaced by Bulgarian 360 KB ones [1]. The
  800-3 version uses 720 KB disks [2], and so does this core.

## Software

Switched on, the Junior starts in BASIC and behaves like a ZX Spectrum. A key combination starts **CP/J** (Control Program for
Junior), a CP/M-compatible system with network support built in. The Poznań team also wrote a Polish version of the Logo language.
There were partly translated versions of WordStar, SuperCalc and dBase, and Pascal, Prolog and C compilers [1].

Elwro supplied about ten manuals, and the WNT publishing house issued four books by the design team. The one about CP/J was
probably the first book in Poland typeset on a computer [1].

## Production and schools

| Date | Event |
|---|---|
| 1986 | first shown at the Poznań International Fair |
| 1987 | first computers reach schools [1]; another source says 4,500 were delivered already in 1986 [2] |
| January 1988 | technical description issued by Elwro [3] |
| 27 March 1991 | report of the Supreme Audit Office (NIK), quoted as giving 13,696 computers made [2] |
| 1993 | about a third of all computers in Polish schools are still Juniors [1]; Elwro is sold to Siemens |

The plan was up to 30,000 a year, which was never reached. The designers write only that more than 10,000 and fewer than
20,000 were made, which agrees with the NIK figure. New Juniors went to almost two thousand schools and universities, and the designers
estimate that about a million pupils used them.

It was not an easy start. Early batches had faulty boards, sockets and drives, installation took weeks, and two computers with the
same number were enough to upset a network. With time the Juniors became an ordinary part of school life.

## Versions

| Version | Notes |
|---|---|
| Elwro 800 Junior | first version |
| Elwro 800-2 Junior | revised board |
| Elwro 800-3 Junior | the last series; **this core shows its start screen and follows its rev. C board** |
| Elwro 804 Junior PC | for home users, with a 3.5" drive; it never reached mass production, probably no more than about 150 were made [2] |

There was also JunServ, a card that let an IBM PC serve a Junior network. It was not mass-produced either [1]. In this core
the `junetd` program plays the same role.

The Elwro 800 Junior is not related to the *Elwro 800*, an industrial computer with a similar name.

## Sources

1. Wojciech Cellary, Paweł Krysztofiak, [Historia polskiego komputera edukacyjnego Elwro 800 Junior](https://www.kti.ue.poznan.pl/sites/default/files/W_Cellary_P_Krysztofiak_Junior_Computerworld_1_2016.pdf), Computerworld 1/2016 (in Polish)
2. [Elwro 800 Junior](https://pl.wikipedia.org/wiki/Elwro_800_Junior), Polish Wikipedia, read on 26 December 2026
3. *Mikrokomputer Elwro 800 Junior. Opis techniczny*, volume I, Zakłady Elektroniczne Elwro, Wrocław, January 1988
4. More photographs and pinouts: [oldcomputer.info](https://oldcomputer.info/8bit/elwro800/index.htm)
