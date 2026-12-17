@echo off
if exist "%LOCALAPPDATA%\SurvivalStarterInstaller" (
    explorer "%LOCALAPPDATA%\SurvivalStarterInstaller"
) else (
    explorer "%TEMP%\SurvivalStarterInstaller"
)
