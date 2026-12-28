# Zátěž při přehrávání

Na počítači s procesorem Apple M1 Pro klesl průměrný čas procesoru na vteřinu přehrávané hudby z 20,96 ms u 1.21 na 20,59 ms u RC4. Změna je −1,79 %. Při opakovaném výběru celých stylů vyšlo prostředních 95 % odhadů mezi −2,43 % a −1,17 %. Tento interval nezahrnuje změnu zařízení, teplotu telefonu ani souběžné procesy.

Všechny styly měly dvě stejná zadání v obou verzích. Pořadí běhu verzí se střídalo. Jeden pracovní proces, po 8 s zahřátí 24 s zvuku při 48 kHz. Průměrná příprava klesla z 529 na 526 ms CPU. Průměrná špička rezidentní paměti byla 113,34 a 113,05 MiB.

Bez měření fyzického telefonu při stejné hlasitosti, přehrávací cestě, teplotě a stavu displeje nelze určit výdrž na baterii. Zvlášť je potřeba ověřit přehrávání na pozadí a režim po zastavení hudby.

[300 dvojic](pairs.tsv) · [Souhrn a otisky](summary.json) · [Měřicí nástroj](../../../../tools/fidelity/cost.py)
