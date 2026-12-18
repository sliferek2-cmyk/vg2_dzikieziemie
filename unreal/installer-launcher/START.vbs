Option Explicit

' Quote a fixed executable or local file path for WScript.Shell.Run.
Function Quoted(ByVal value)
    Quoted = Chr(34) & value & Chr(34)
End Function

' Display a startup failure without starting a console window.
Sub Fail(ByVal message)
    MsgBox message, vbCritical, "SurvivalStarter Installer"
    WScript.Quit 1
End Sub

' Start the graphical installer directly; no cmd.exe or batch file is involved.
Sub Main()
    Dim fso, shell, folder, executable, launcher, command, mode, rc
    Set fso = CreateObject("Scripting.FileSystemObject")
    Set shell = CreateObject("WScript.Shell")
    folder = fso.GetParentFolderName(WScript.ScriptFullName)
    launcher = fso.BuildPath(folder, "Launcher.ps1")
    executable = shell.ExpandEnvironmentStrings("%SystemRoot%") & "\System32\WindowsPowerShell\v1.0\powershell.exe"
    If Not fso.FileExists(launcher) Then Fail "Missing Launcher.ps1. Extract the complete ZIP first."
    If Not fso.FileExists(executable) Then Fail "Windows PowerShell was not found."
    mode = ""
    Select Case LCase(fso.GetBaseName(WScript.ScriptFullName))
        Case "start-offline": mode = " -ForceOffline"
        Case "update-and-run": mode = " -AutoPreview"
    End Select
    ' Only explicit, allowlisted testing flags are accepted; no arbitrary commands.
    If WScript.Arguments.Count > 1 Then Fail "Unsupported command line."
    If WScript.Arguments.Count = 1 Then
        Select Case LCase(WScript.Arguments(0))
            Case "-selftest": mode = mode & " -SelfTest"
            Case "-preflightonly": mode = mode & " -PreflightOnly"
            Case Else: Fail "Unsupported command line."
        End Select
    End If
    shell.CurrentDirectory = folder
    command = Quoted(executable) & " -NoProfile -STA -WindowStyle Hidden -ExecutionPolicy Bypass -File " & Quoted(launcher) & mode
    On Error Resume Next
    rc = shell.Run(command, 0, False)
    If Err.Number <> 0 Then
        Dim detail
        detail = Err.Description
        On Error GoTo 0
        Fail "Unable to launch installer: " & detail
    End If
    On Error GoTo 0
End Sub

Main
