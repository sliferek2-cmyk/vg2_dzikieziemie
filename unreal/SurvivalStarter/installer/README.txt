SurvivalStarter — Instalator graficzny 1.2 (Windows 10/11, UE 5.9)
================================================================

1. Rozpakuj CAŁE archiwum ZIP do osobnego folderu. Nie uruchamiaj z podglądu ZIP.
2. Uruchom START.bat. Otworzy się okno instalatora po polsku.
3. Wskaż katalog zawierający SurvivalStarter.uproject oraz silnik D:\EPIC\UE_5.9.
4. Kliknij „Aktualizuj i uruchom”. Jeśli nie ma planu, instalator sam go pobierze.
5. Przejrzyj listę ADD/REPLACE i commit GitHub, następnie potwierdź komunikat. Aktualizacja użyje
   dokładnie sprawdzonego commitu i odrzuci zmianę planu na dysku.
6. Kompilacja może trwać dłużej. Nie zamykaj okna podczas operacji.

Inne funkcje:
- Backup: kopia całego projektu obok katalogu projektu, w <nazwa>_Backups.
- Kompiluj i uruchom: bez pobierania aktualizacji.
- Odtwórz kopię: do nowego pustego folderu, bez nadpisywania oryginału.
- Otwórz raporty: dane aktualnej operacji.
- Logi Unreal Engine: folder Saved\Logs w projekcie.
- UPDATE-AND-RUN.bat: otwarcie GUI i automatyczny podgląd planu (bez instalacji).
- CONSOLE.bat: awaryjny interfejs tekstowy.
- OPEN-LOGS.bat: otwarcie folderu raportów niezależnie od GUI.

Jeśli okno się nie otwiera:
START.bat przed uruchomieniem GUI zapisuje log i sprawdza składnię PowerShell.
Folder: %LOCALAPPDATA%\SurvivalStarterInstaller\Startup
Awaryjnie: %TEMP%\SurvivalStarterInstaller\Startup
Logi operacji: %LOCALAPPDATA%\SurvivalStarterInstaller\Reports
Log GUI: Reports\GUI-*.log (zapis kliknięć i usterek interfejsu).
Z każdej operacji: stdout.log, stderr.log, Installer.log (jeśli worker
rozpoczął pracę), Preview.json po poprawnym planie, Build.log (jeśli rozpoczęła się kompilacja).
Wyślij najnowszy startup-*.log lub cały folder raportu. Jeśli edytor
zamyka się później, dołącz także Saved\Logs\SurvivalStarter.log.

Źródło: https://github.com/sliferek2-cmyk/vg2_dzikieziemie
Gałąź testowa: chatgpt/ue59-survival-starter (niepodpisane wydanie testowe).
Pobieranie wymaga dostępu do publicznego GitHub API i raw.githubusercontent.com.
Zarządzane pliki: C++/nagłówki/targety/Build.cs, wybrane INI i .uproject.
Istniejące DefaultEngine.ini, Content, Saved i niezarządzane pliki nie są
nadpisywane przez aktualizację. Pliki usunięte z GitHub nie są usuwane lokalnie.
Po nieudanej kompilacji instalator próbuje przywrócić zmienione pliki źródłowe
i konfiguracyjne; pliki wygenerowane mogą wymagać ponownej kompilacji.
Pełna kopia zapasowa pozostaje na dysku. Zamknij edytor przed operacją.
Instalator nie instaluje Visual Studio ani SDK, nie wymaga administratora.

TESTS.bat: testy jednostkowe, syntetyczny E2E backup/update/rollback i test
otwarcia rzeczywistego okna WinForms na Windows. Nie jest to test UE.
tests\E2E-Windows.ps1: oddzielna próba z prawdziwym UE; sprawdź jej parametry.
Testów PowerShell/WinForms ani kompilacji Unreal nie uruchomiono w środowisku
Linux, w którym przygotowano tę paczkę. Potrzebna weryfikacja na Windows.
