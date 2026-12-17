SURVIVALSTARTER INSTALLER 1.0 — Windows 10/11 x64, PowerShell 5.1+
==================================================================
1. Rozpakuj ZIP do osobnego katalogu (np. C:\UE_Installer).
2. Zamknij Unreal Editor i zapisz lokalne zmiany.
3. Uruchom START.bat, wybierz 1; albo bezposrednio UPDATE-AND-RUN.bat.
4. Wskaz folder SurvivalStarter (ten obok SurvivalStarter.uproject).
   Instalator proponuje znana lokalizacje w Downloads, jesli istnieje.
   Mozesz tez podac nowy, pusty folder, aby zainstalowac prototyp od zera.
5. Sprawdz liste ADD/REPLACE i wpisz TAK. Instalator pobierze i zweryfikuje
   kod, wykona backup istniejacego projektu, podmieni pliki, skompiluje
   SurvivalStarterEditor i uruchomi UnrealEditor z projektem.

Dostepne opcje:
  1 - aktualizacja + backup zmienianego projektu + build + uruchomienie
  2 - pelna kopia zapasowa (bez aktualizacji)
  3 - kompilacja lokalnego projektu i uruchomienie (bez pobierania)
  4 - odtworzenie backupu do NOWEGO pustego folderu, bez nadpisywania oryginalu

Backup: obok katalogu projektu, np. SurvivalStarter_Backups\DATA-ID.
Kopia obejmuje caly folder (Source, Config, Content, Saved, Binaries itd.).
Moze zajac duzo miejsca. Nie kopiuje linkow/junctions: odmawia pracy
gdy je wykryje. Sprawdza liczbe i rozmiar plikow, a dla podmienianych
plikow dodatkowo porownuje hash. Przy braku zmian backup nie jest
tworzony automatycznie; opcja 2 zawsze pozwala wykonac nowy backup.

Aktualizacja: zawsze aktualny commit testowej galezi GitHub
sliferek2-cmyk/vg2_dzikieziemie: chatgpt/ue59-survival-starter.
Pobrania sa przypiete do pelnego SHA commitu i weryfikowane wzgledem
identyfikatorow blobow Git. To nie jest podpis cyfrowy wydawcy.
Internet i dostep do publicznego GitHuba sa wymagane do aktualizacji.
Program nie pobiera ani nie uruchamia skryptow instalatora z repo;
aktualizuje tylko dozwolone zrodla C++, konfiguracje, uproject, README
i przenosne testy. Kod C++ zostanie skompilowany i uruchomiony po zgodzie.
Nie wymaga uprawnien administratora; -ExecutionPolicy Bypass jest
ustawione tylko dla procesu PowerShell uruchamiajacego ten skrypt.

Zachowuje istniejace Config/DefaultEngine.ini, Content, Saved i
nieznane pliki. Nie usuwa plikow usunietych z repo (przy przyszlych
zmianach ich usuwanie wymaga recznego przegladu). Wlasne modyfikacje
innych plikow Source / Config widac na liscie REPLACE: przed
zatwierdzeniem porownaj je, jesli zmieniales kod. Backup pozwala
odzyskac stara wersje. Nowe mapy z repo nie sa instalowane.

Przy bledzie kopiowania lub kompilacji instalator probuje przywrocic
podmienione pliki z backupu i usunac jedynie nowe pliki tej aktualizacji.
Nie przywraca automatycznie wygenerowanych Intermediate/Binaries.
Nie uruchamia edytora po nieudanym buildzie. Uzyj opcji 4, aby odtworzyc
pelny backup w nowym folderze i zbuduj ponownie.

Domyslny silnik D:\EPIC\UE_5.9. Inne polozenie:
START.bat -EnginePath "E:\UE_5.9" -ProjectPath "C:\Gry\SurvivalStarter"
UPDATE-AND-RUN.bat -ProjectPath "C:\Gry\SurvivalStarter"

Raporty: %LOCALAPPDATA%\SurvivalStarterInstaller\Reports\DATA-ID\
Installer.log i Build.log; nie wysylaja sie automatycznie.
Przejrzyj dane lokalne przed przeslaniem.

Testy: TESTS.bat (syntetyczne testy jednostkowe/integracyjne Windows,
bez sieci i bez UE). Prawdziwy E2E z kopia projektu:
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\E2E-Windows.ps1 -DisposableProjectPath "C:\Gry\UE-Installer-E2E-1"
Nie uruchamiano PowerShell, Windows, UE ani prawdziwego E2E podczas
przygotowania tej wersji w Linux. Testy sa dostarczone do weryfikacji.
