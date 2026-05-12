# BPC-VBA SEMESTRÁLNÍ PROJEkT

Téma: *Detekce SQL injection*

Zadání: Napište program, který simuluje jednoduchou databázovou aplikaci a detekuje pokusy o SQL Injection. Program by měl umožnit uživateli zadat dotaz (např. SELECT nebo INSERT) a analyzovat, zda obsahuje potenciálně nebezpečné vstupy, jako např. ```' OR 1=1 --``` apod.

Členové skupiny:
- Michal Himer (269701)
- Šimon Hohl (257108)
- Ivana Dorčáková (268934)

---

## O projektu

Program implementuje vrstvu mezi uživatelským vstupem a databází, která analyzuje příchozí SQL dotaz a podle úrovně hrozby ho propustí, sanituje, nebo zamítne. Databáze je in-memory (statické pole struktur) — cílem projektu je demonstrovat **mechaniku detekce SQL injection**, ne provozovat reálný databázový engine, takže napojení na MySQL či SQLite by bylo zbytečnou závislostí navíc.

Zpracování jednoho dotazu má čtyři kroky:

1. `input_read_line` přečte řádek ze stdin
2. `detector_analyze` vrátí úroveň hrozby (`SAFE` / `WARNING` / `DANGEROUS`)
3. `input_sanitize` odstraní komentáře a středníky
4. `db_execute_query` provede `SELECT` nebo `INSERT` nad in-memory tabulkou

## Struktura projektu

Kód jsme rozdělili na tři moduly, aby každý dělal jednu věc a šel testovat zvlášť:

| Modul | Co řeší |
|-------|---------|
| `input.c` | čtení vstupu od uživatele a jeho očištění |
| `detector.c` | rozpoznávání útoků podle známých vzorů |
| `database.c` | minimální simulace tabulky `users` |
| `main.c` | propojení všech tří dohromady |

Toto rozdělení nám zároveň umožnilo psát unit testy přes CUnit — každý modul má vlastní sadu testů.

## Detekce (detector.c)

Detektor pracuje nad statickou tabulkou pravidel. Každé pravidlo je `struct rule_t` se třemi položkami: `pattern` (řetězec se signaturou útoku), `description` (text pro výpis) a `level` z enumu `threat_level_t`.

Funkce `detector_analyze` provede lineární průchod přes všechna pravidla a pro každé volá `strstr` nad vstupem. Vrací **maximum** z nalezených úrovní — pokud dotaz odpovídá více pravidlům najednou (např. obsahuje současně `' OR 1=1` i komentářovou sekvenci `--`), aplikace musí reagovat na nejvážnější z nich.

Pomocná funkce `to_lower_str` převádí vstup i vzor na malá písmena, takže porovnávání je case-insensitive. Bez tohoto kroku by útočník triviálně obešel detekci zápisem typu `uNiOn SeLeCt`.

**Volba vzorů.** Tabulka pokrývá čtyři kategorie útoků dokumentované v OWASP:

- **Tautologie** (`' OR 1=1`, `' OR '1'='1`) — vyhodnocení podmínky je vždy `TRUE`, čímž útočník obejde např. ověření hesla v `WHERE`.
- **Komentářové útoky** (`--`, `#`, `/*`) — komentářová sekvence ukončí parsování dotazu, čímž útočník odstraní zbytek SQL příkazu.
- **UNION-based** (`UNION SELECT`, `UNION ALL SELECT`) — útočník připojí vlastní `SELECT` a získá data z dalších tabulek.
- **Stacked queries** (`; DROP`, `; DELETE`, `; INSERT`, `; UPDATE`) — středník odděluje dotazy a umožňuje spuštění libovolné DDL/DML operace.

Pravidla typu `' OR `, `' AND ` nebo `EXEC(` jsou klasifikována jen jako `WARNING` — samostatně nepředstavují přímý útok, ale signalizují dotaz, který je vhodné před provedením sanitovat.

## Sanitizace (input.c)

`input_sanitize` provádí jednoprůchodový filtr nad vstupem. Iteruje znak po znaku, podezřelé sekvence zahazuje a zbytek kopíruje do výstupního bufferu:

- `--` a `#` — line comment v SQL; od pozice výskytu se zahazuje zbytek vstupu
- `/* ... */` — block comment; iterátor se posune až za uzavírací sekvenci
- `;` — separator stacked queries; znak se vypustí

Implementace záměrně **není** plnohodnotný SQL parser — postačuje filtr nad množinou metaznaků, které využívají signatury z `detector.c`. Po hlavní smyčce se ještě ořežou trailing whitespace, které mohou vzniknout odstraněním komentářů.

`input_read_line` je tenký wrapper nad `fgets` se strip přívažkem `\n`. Použití `fgets` místo `scanf("%s")` je nutné proto, že `scanf` ukončí čtení na první whitespace, zatímco SQL dotazy běžně obsahují mezery.

## In-memory databáze (database.c)

Tabulka je reprezentována globální strukturou `db_table_t` — pole řádků pevné velikosti, každý řádek pole stringů s pevnou délkou (`DB_MAX_ROWS`, `DB_MAX_FIELDS`, `DB_FIELD_LEN` v hlavičce). Volba statické alokace eliminuje práci s `malloc`/`free` a zjednodušuje testování.

`db_execute_query` rozpozná typ dotazu podle prvního klíčového slova:

- **SELECT** — pokud následuje `WHERE`, předá se klauzule funkci `db_select_where`, která ji parsuje ve formátu `sloupec = hodnota`; jinak se vypíše celá tabulka.
- **INSERT** — vyhledá se `VALUES (...)`, hodnoty oddělené čárkou se načtou do nového řádku.
- Vše ostatní vrací chybu (`UPDATE` a `DELETE` nejsou implementovány záměrně, aby zůstal scope projektu úzký).

`db_select_where` podporuje escapovanou uvozovku `''` v rámci hodnoty, což odpovídá chování standardního SQL stringu po průchodu sanitizací. `find_column` hledá název sloupce case-insensitive, takže `WHERE Username = 'admin'` i `WHERE username = 'admin'` ukazují na stejný index.

## Architektura

Projekt je rozdělen do tří nezávislých modulů (`input`, `detector`, `database`) propojených v `main.c`. Důvody:

1. **Izolace odpovědností** — každý modul má jasně ohraničený rozsah a vlastní hlavičkový soubor s veřejným API. Změna detekčních pravidel nevyžaduje úpravu parseru SQL ani I/O vrstvy.
2. **Testovatelnost** — `test/test.c` volá `detector_analyze`, `input_sanitize` a `db_execute_query` přímo, bez nutnosti simulovat stdin nebo zachytávat výstup celé aplikace. Coverage report (`make coverage`) měří moduly samostatně.
3. **Linearita běhu** — `main.c` obsahuje pouze řídicí smyčku v pořadí *read → analyze → sanitize → execute*. Žádná business logika se v něm nenachází; všechny rozhodovací uzly (klasifikace hrozby, parsování dotazu) jsou v příslušných modulech.

## Testování

Testovací sada (`test/test.c`) je postavená nad knihovnou **CUnit** v Basic módu. Každý modul má vlastní suite, takže výpadek jednoho testu neovlivní běh ostatních a v reportu je hned vidět, ve které vrstvě chyba vznikla.

### Input_Suite

| Test | Co ověřuje |
|------|-----------|
| `test_input_sanitize` | sanitizér odstraní `--`, `/* */`, `#` a `;`, čistý dotaz nechá beze změny |
| `test_input_read_line` | `input_read_line` přečte řádek z mockovaného stdinu a oddělí koncové `\n` |
| `test_input_null_buffer` | volání s `NULL` bufferem nesmí spadnout a musí vrátit `NULL` |

Pro test čtení vstupu se testovací řetězec zapíše do dočasného souboru a přes `freopen` se na něj přesměruje `stdin`. Po doběhnutí testu se stdin vrací na terminál (`/dev/tty` na Unixu, `CON` na Windows) a dočasný soubor se maže.

### Database_Suite

| Test | Co ověřuje |
|------|-----------|
| `test_db_lifecycle` | `db_init` naplní tabulku třemi výchozími řádky, `db_cleanup` ji vyprázdní |
| `test_db_queries` | `SELECT` nemění počet řádků, validní `INSERT` přidá právě jeden řádek se správnými hodnotami, malformovaný `INSERT` i nepodporovaný `DELETE` tabulkou nehnou |

Testy pracují přes accessory `db_row_count()` a `db_get_field(row, col)` deklarované v `database.h`, takže nesahají na interní strukturu `db_table_t`. Změna reprezentace tabulky tak nevyžaduje úpravu testů.

### Detector_Suite

| Test | Co ověřuje |
|------|-----------|
| `test_detector_analyze` | každé pravidlo z `detector.c` má vlastní vstup, který musí klasifikovat na očekávanou úroveň (`SAFE` / `WARNING` / `DANGEROUS`) |
| `test_empty_input` | prázdný řetězec se klasifikuje jako `SAFE` |
| `test_buffer_overflow_protection` | vstup delší než interní 2048bajtový buffer detektor zpracuje bez pádu |

Test je psaný data-driven — pole `cases[]` obsahuje dvojice `{vstup, očekávaná úroveň}`, smyčka projde všechny. Přidání nového vzoru do `detector.c` se tak v testu zrcadlí jediným řádkem. Pro čitelnost jsou navíc zavedena lokální makra `SAFE`, `WARNING`, `DANGEROUS` mapovaná na hodnoty enumu `threat_level_t` — testy tak nezávisí na konkrétních číselných hodnotách.

## Sestavení a spuštění

```bash
make            # přeloží program (binárka injection-detection)
make run        # spustí interaktivní režim
make test       # spustí CUnit testy
make test-demo  # rychlá ukázka 4 typů vstupů
make coverage   # gcov coverage report
```

Pro testy je potřeba mít nainstalovaný CUnit.
