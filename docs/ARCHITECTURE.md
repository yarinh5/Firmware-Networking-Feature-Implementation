## ארכיטקטורה: Firmware Networking Feature Implementation

### רכיבים
- `hw/SimNic`: דגם חומרה עם:
  - מרחב רגיסטרים MMIO: `CTRL/STATUS/INTR/FEATURE/QOS/MAILBOX`.
  - FIFO לקבלת חבילות RX.
  - יצירת אירועים: Link Up, RX Available.
  - סימולציית UDP checksum offload (פישוט).
- `fw/Firmware`:
  - רישום callback לאינטרפט חומרה.
  - ISR: טיפול ב־`INTR_LINK_EVENT` ו־`INTR_RX_AVAIL`.
  - Mailbox FW→SW: כתיבת `TYPE/LEN/FLAGS` ו־Doorbell.
- `sw/host_app`:
  - קונפיגורציית פיצ'רים (Checksum/QoS).
  - הזרקת אירועים (Link/RX) דרך `SW_CMD`.
  - קריאת Mailbox והדפסת מידע.

### זרימת נתונים: HW → FW → SW
1. SW מאפשר RX ו־Checksum Offload (כתיבה ל־`CTRL`/`FEATURE_EN`).
2. SW מזריק LINK UP (`SW_CMD_INJECT_LINK_UP`).
3. HW מעדכן `STATUS.LINK_UP` ומרים `INTR_LINK_EVENT`.
4. FW (ISR) קורא את הסטטוס, כותב Mailbox: `TYPE=LINK, LEN=1`, ומצלצל בדלת (`MB_DOORBELL=1`).
5. SW פולינג ל־Mailbox, קורא ומאפס `MB_DOORBELL`.
6. SW מזריק חבילת RX (`SW_CMD_INJECT_RX`), HW דוחף ל־RX FIFO ומרים `INTR_RX_AVAIL`.
7. FW (ISR) מרוקן RX, לכל חבילה כותב Mailbox: `TYPE=RX_PACKET`, `LEN=payloadLen`, `FLAGS` (offload+checksumOk+srcPort).
8. SW קורא, מדפיס, ומאפס דלת.

### מודולריות וקוד
- `include/nic_regs.h`: הגדרות MMIO, ביטים, טיפוסי אירוע ו־RxPacket.
- `hw/`: לוגיקת חומרה בלבד; ממשק MMIO ומדיניות אינטרפט.
- `fw/`: לוגיקת ISR, תיבות דואר ו־policy-side (ללא ידע על יישום SW).
- `sw/`: CLI דמו; תלוי רק ב־MMIO ציבורי.

### Debug & Simulation
- סימולציה נקייה מתזמונים קשיחים; ISR נקרא סינכרונית.
- לתרחישים ריאליסטיים יותר:
  - ריצת ISR בת׳רד נפרד.
  - הוספת עיכובים/ג'יטר.
  - הרחבת RX לרינג דסקריפטורים.
- Debug ברמת FW:
  - עקוב אחרי `INTR_STATUS` (W1C) ו־`MB_DOORBELL`.
  - הדפסות (לוגים) ב־SW מאפשרות ויזואליזציה מהירה.
- JTAG/Simulation:
  - בחומרה אמיתית, ISR היה נמדד דרך JTAG/trace; כאן, ה־callback מדמה חיבור IRQ ל־FW core.

### QoS (Skeleton)
- `FEATURE_EN.FEAT_QOS_ENABLE` ו־`QOS_CFG` מראים כיצד SW מקנפג policy.
- בנייה עתידית: שני תורים ל־TX, מתזמן SP/WRR, counters סטטיסטיים.

### הרחבות אפשריות
- הוספת ICMP Echo (Ping) ב־FW.
- צמצום איבוד Mailbox (להוסיף תור Mailbox במקום יחיד).
- תמיכה ב־TSO/LSO ו־RSS מדומים.
- מעבר לפרוטוקול מלא (UDP Echo / HTTP over TCP) אם נדרש.


