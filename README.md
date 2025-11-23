# Firmware Networking Feature Implementation (Simulated NIC)

פרויקט דמו שמדגים אינטגרציית HW/FW/SW עבור יכולת רשת ב־NIC מדומה:
- חומרה (סימולציה): מודל NIC עם MMIO, אירועים (Link/RX), ו־offload לצ'קסום UDP.
- קושחה (FW): מטפלת באינטרפטים, קוראת אירועי חומרה ומדווחת ל־SW דרך mailbox.
- תוכנה (SW): מגדירה יכולות (QoS/Checksum), מזריקה אירועים, קוראת mailbox ומדפיסה לוג.

## Build & Run (Windows)
1. התקן CMake וקומפיילר (MSVC/Clang/MinGW).
2. מתוך תיקיית הפרויקט:
   ```
   cmake -S . -B build
   cmake --build build --config Release
   ```
3. הרצה:
   - אם נוצר בינארי יחיד: `build/host_app.exe`
   - אם Multi-Config: `build/Release/host_app.exe`

או השתמש בסקריפט:
```
scripts\\run_demo.bat
```

## מה הפרויקט מדגים
- HW→FW→SW: אירוע חומרה (Link/RX) מעורר ISR בקושחה → FW מעדכן תיבת דואר → SW קורא ומטפל.
- Offload: סימולציית UDP checksum offload בחומרה ומסירת סטטוס ל־SW.
- QoS: קונפיגורציה בסיסית (stub) להמחשת ממשק, להרחבה עתידית.

תיעוד ארכיטקטורה, דיבוג ותכנון: ראה `docs/ARCHITECTURE.md`.


