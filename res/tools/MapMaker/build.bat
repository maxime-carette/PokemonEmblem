@echo off
rem Compile MapMaker.exe dans le dossier res (utilise le csc fourni avec Windows / .NET Framework 4)
cd /d "%~dp0"
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ /out:..\..\MapMaker.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll MapMaker.cs
