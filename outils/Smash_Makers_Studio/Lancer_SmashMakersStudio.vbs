' Smash Makers Studio - lanceur silencieux (aucune fenetre noire)
Option Explicit
Dim fso, sh, d
Set fso = CreateObject("Scripting.FileSystemObject")
Set sh = CreateObject("WScript.Shell")
d = fso.GetParentFolderName(WScript.ScriptFullName)
sh.CurrentDirectory = d
sh.Run "powershell.exe -NoProfile -ExecutionPolicy Bypass -STA -WindowStyle Hidden -File """ & d & "\SmashMakersStudio.ps1""", 0, False
