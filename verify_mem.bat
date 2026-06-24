@echo off
setlocal enabledelayedexpansion
set OK=0
set FAIL=0
set FAIL_LIST=
for %%p in (
    logo sprite-test doom-fire fizzlefade matrix-test metadata-test
    particle raycaster rotozoom scrolly-tile tilt timer-test
    tween-demo tween-test waveform-demo jpeg mp3 audio-test profiler-test
) do (
    set DATA_ADDR=0
    set BSS_ADDR=0
    for /f "tokens=1,4" %%a in ('arm-none-eabi-size -A "%%p\build\%%p.elf" 2^>nul') do (
        if "%%a"==".data" set DATA_ADDR=%%b
        if "%%a"==".bss" set BSS_ADDR=%%b
    )
    set DATA_OK=0
    set BSS_OK=0
    if !DATA_ADDR! geq 604241920 if !DATA_ADDR! leq 605028351 set DATA_OK=1
    if !BSS_ADDR! geq 604241920 if !BSS_ADDR! leq 605028351 set BSS_OK=1
    if !DATA_OK! equ 1 if !BSS_OK! equ 1 (
        echo [OK] %%p
        set /a OK+=1
    ) else (
        echo [FAIL] %%p  .data=!DATA_ADDR! .bss=!BSS_ADDR!
        set /a FAIL+=1
        set FAIL_LIST=!FAIL_LIST! %%p
    )
)
echo.
echo ===== PASS: %OK%  FAIL: %FAIL% =====
if !FAIL! gtr 0 echo Failed:!FAIL_LIST!
