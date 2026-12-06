# EcoLab1. Нахождение корней полинома (`roots`) и события через Connection Point (лабораторная 3)

Три компонента технологии АОМК (ACOM / Eco OS) на языке C находят все корни полинома, в том числе комплексные:

`p(x) = c₀·xⁿ + c₁·xⁿ⁻¹ + … + cₙ`

Это аналог функции `roots` в MATLAB. В лабораторной 1 я реализовала сами алгоритмы, в лабораторной 3 добавила к компоненту
`EcoLab1` события: пока метод считает корни, он сообщает клиенту о каждой итерации.

## Компоненты и алгоритмы

| Компонент | Алгоритм | CID |
|---|---|---|
| `EcoLab1` | Дюран–Кернер | `011BF193-DAAC-48E0-B83B-3A8618D23C4C` |
| `EcoPolyAberth` | Аберт–Эрлих | `C1642CE5-94A7-40DE-8F79-D08B659EAEED` |
| `EcoPolyLaguerre` | Лагерр | `9EEDAACC-3D71-44FA-A560-8DB94D0499F1` |

Все три реализуют `IEcoPolynomialMath`: `roots` (double), `rootsf` (float), `rootsl` (long double). Клиент выбирает
алгоритм, загружая компонент с шины по его CID.

## Что сделано в лабораторной 3

### Идея

Источник события это компонент, а приёмник (sink) это объект клиента. Клиент сам реализует интерфейс событий и
передаёт его компоненту через точку подключения, а компонент вызывает его методы. События я привязала к
Дюрану–Кернеру, потому что он итерационный: по ходу счёта есть что сообщать. Аберт–Эрлих и Лагерр не менялись.

### Интерфейс событий

В `SharedFiles/IEcoLab1Events.h` описан интерфейс `IEcoLab1Events` с новым IID и одним методом:

`int16_t OnIteration(me, uint32_t iteration, double maxstep)`

- `iteration` — номер завершённой итерации;
- `maxstep` — максимальное значение относительного шага среди всех корней на данной итерации: `|delta| / (1 + |z|)`. По этому значению проверяется условие сходимости.

### Источник событий

Компонент `CEcoLab1` теперь поддерживает два интерфейса: `IEcoPolynomialMath` и `IEcoConnectionPointContainer`.
Второй получается через `QueryInterface`. Таблица методов контейнера лежит в структуре компонента следом за
таблицей `IEcoPolynomialMath`, а `AddRef` и `Release` контейнера просто вызывают те же методы компонента, чтобы счётчик
ссылок был общий.

Точка подключения создаётся в `Init` и освобождается в `Delete`. Если к этому моменту клиент не отписался, точка
сама отпускает приёмника.

Уведомление вызывается в `EcoPolyDK_Core` в конце каждой итерации, до проверки условия сходимости. Поэтому
приёмник получает и последнюю итерацию, на которой метод останавливается. Ядру нужно знать, какому компоненту
отправлять событие, поэтому я передаю компонент через параметр `context`. Для этого в `EcoPolyCommon.h` добавлены
обёртки `EcoPoly_RootsWithContext*`. Обычные обёртки из лабораторной 1 остались, Аберт и Лагерр ими пользуются.

### Точка подключения

Реализована в `CEcoLab1ConnectionPoint.c`:

- `Advise` проверяет через `QueryInterface`, что объект поддерживает интерфейс `IEcoLab1Events`, сохраняет приёмник и возвращает cookie.
- `Unadvise` по cookie убирает приёмника;
- `GetConnectionInterface` возвращает IID интерфейса событий;
- `GetConnectionPointContainer` возвращает контейнер;
- `EnumConnections` возвращает перечислитель подключений.

Контейнер поддерживает методы `FindConnectionPoint` (поиск точки подключения по IID; в данной реализации поддерживается только `IEcoLab1Events`) и `EnumConnectionPoints`.

Методы `EnumConnections` и `EnumConnectionPoints` возвращают перечислители `IEcoEnumConnections` и `IEcoEnumConnectionPoints` соответственно. Их реализации вынесены в отдельные файлы и включают стандартные методы `Next`, `Skip`, `Reset` и `Clone`.

Перечислители реализованы для поддержки стандартных интерфейсов Connection Point API и обеспечения возможности просмотра подключений и точек подключения. Они не участвуют непосредственно в подписке, отписке или отправке событий. В данной реализации связь остаётся 1:1: компонент отправляет событие единственному подключённому приёмнику. В тесте перечислители не используются, поскольку для проверки события достаточно методов `FindConnectionPoint`, `Advise` и `Unadvise`.

Приёмник пока один, поэтому если подключить второго, не отписав первого, `Advise` вернёт ошибку. Для подключения приёмника после этого необходимо сначала выполнить `Unadvise` с cookie текущего подключения.

### Приёмник и тест

Приёмник `TestEventSink` лежит в `UnitTestFiles/SourceFiles/EcoLab1_EventsTest.c`. Он реализует `IEcoLab1Events`
и в `OnIteration` увеличивает счётчик и печатает строку. Функция `TestLab1Events` делает так:

1. запрашивает у компонента `IEcoConnectionPointContainer`;
2. находит точку для `IEcoLab1Events` через `FindConnectionPoint`;
3. подключает приёмника через `Advise` и получает cookie;
4. считает корни полинома `x² − 3x + 2`, во время счёта приходят события;
5. проверяет, что получено хотя бы одно событие;
6. выполняет `Unadvise` только в случае успешной подписки, проверяет результат отписки и сообщает об успехе или ошибке;
7. освобождает полученные интерфейсы.

Тест отслеживает состояние подписки: если Advise завершился ошибкой, Unadvise не вызывается. Если отписка завершается ошибкой, тест фиксирует это как неудачу.

Тест вызывается из `EcoMain` и входит в общий счётчик `TOTAL`.

## Какие файлы добавлены и изменены

Новые:

| Файл | Назначение |
|---|---|
| `SharedFiles/IEcoLab1Events.h` | интерфейс событий и его IID |
| `HeaderFiles/CEcoLab1ConnectionPoint.h`, `SourceFiles/CEcoLab1ConnectionPoint.c` | контейнер, точка подключения, отправка события |
| `HeaderFiles/CEcoLab1EnumConnections.h`, `SourceFiles/CEcoLab1EnumConnections.c` | перечислитель подключений |
| `HeaderFiles/CEcoLab1EnumConnectionPoints.h`, `SourceFiles/CEcoLab1EnumConnectionPoints.c` | перечислитель точек подключения |
| `UnitTestFiles/EcoLab1_Test.h`, `UnitTestFiles/SourceFiles/EcoLab1_EventsTest.c` | приёмник и тест событий |

Изменённые:

| Файл | Что изменилось |
|---|---|
| `HeaderFiles/CEcoLab1.h` | добавлены таблица контейнера и указатель на точку подключения |
| `SourceFiles/CEcoLab1.c` | `QueryInterface` для контейнера, создание и удаление точки, вызов события в цикле |
| `HeaderFiles/EcoPolyCommon.h` | обёртки `EcoPoly_RootsWithContext*` |
| `UnitTestFiles/SourceFiles/EcoLab1.c` | вызов `TestLab1Events` |
| Xcode-проекты, `AssemblyFiles/Linux/gcc_v132/Makefile` и `MakefileExe` | добавлены новые `.c` файлы |

Фабрики, Аберт, Лагерр и `IEcoPolynomialMath` не менялись.

## Сборка и запуск

### macOS, Xcode

Проекты лежат в `AssemblyFiles/Mac/Xcode_v123/`.

1. Откройте `EcoLab1.xcodeproj`, выберите схему `Static` (или `Dynamic`) и выполните Build.
2. Откройте `EcoLab1UnitTest.xcodeproj`, выберите схему `Static` и выполните Run.

Из терминала, из корня репозитория:

```bash
xcodebuild -project AssemblyFiles/Mac/Xcode_v123/EcoLab1.xcodeproj -scheme Static build
xcodebuild -project AssemblyFiles/Mac/Xcode_v123/EcoLab1.xcodeproj -scheme Dynamic build
xcodebuild -project AssemblyFiles/Mac/Xcode_v123/EcoLab1UnitTest.xcodeproj -scheme Static build
```

### Linux, GCC

Для Linux есть `AssemblyFiles/Linux/gcc_v132/Makefile` и `MakefileExe`. Собирать нужно из этой папки, предварительно
указав пути к Eco Framework:

```bash
make -f Makefile
make -f MakefileExe
```
Makefile и MakefileExe подготовлены и проверены в режиме предварительного просмотра команд сборки (make -n). Фактическая компиляция и запуск тестов под Linux не выполнялись.

## Результат

На macOS собрались `Static`, `Dynamic` и `EcoLab1UnitTest`. Запуск тестового приложения даёт такой вывод
(для `x² − 3x + 2` метод сходится за 7 итераций, `maxstep` быстро убывает):

```text
[EVENT TEST] Successfully subscribed, cookie = 1
[EVENT] Iteration 1, maxstep = 2.53861708309
[EVENT] Iteration 2, maxstep = 0.418329806283
[EVENT] Iteration 3, maxstep = 0.0616996901742
[EVENT] Iteration 4, maxstep = 0.00358711507792
[EVENT] Iteration 5, maxstep = 7.33636861976e-06
[EVENT] Iteration 6, maxstep = 4.87747052868e-13
[EVENT] Iteration 7, maxstep = 7.99863243454e-32
[PASS] OnIteration received 7 event(s)
...
TOTAL: 99 of 99 tests passed
```

Итого 99 проверок: 98 из лабораторной 1 (по три алгоритма и сравнения между ними) и одна новая проверка событий.

## Коды возврата `roots / rootsf / rootsl`

| Код | Значение |
|---|---|
| `0` `ECO_POLY_OK` | успех |
| `1` `ECO_POLY_WARN_LOWACC` | корни найдены, точность снижена |
| `-1` `ECO_POLY_ERR_ARG` | нулевой указатель или `num_coeffs == 0` |
| `-2` `ECO_POLY_ERR_ZERO` | все коэффициенты нулевые |
| `-3` `ECO_POLY_ERR_DEGREE` | степень больше `ECO_POLY_MAX_DEGREE` (32) |
| `-4` `ECO_POLY_ERR_NOCONV` | итерации не сошлись |

## Пример использования

Корни полинома:

```c
double c[3] = { 1, -3, 2 };            /* x^2 - 3x + 2 */
EcoComplexD roots[2];                  /* на каждый корень нужна пара re, im */
uint32_t rootCount = 0;
int16_t result = pAlg->pVTbl->roots(pAlg, c, 3, roots, &rootCount);   /* корни 2 и 1 */
```

Подключение к событиям:

```c
IEcoConnectionPointContainer* pCPC = 0;
IEcoConnectionPoint* pCP = 0;
uint32_t cookie = 0;

pAlg->pVTbl->QueryInterface(pAlg, &IID_IEcoConnectionPointContainer, (void**)&pCPC);
pCPC->pVTbl->FindConnectionPoint(pCPC, &IID_IEcoLab1Events, &pCP);
pCP->pVTbl->Advise(pCP, (IEcoUnknownPtr_t)pSink, &cookie);

/* считаем корни, приходят события OnIteration */

pCP->pVTbl->Unadvise(pCP, cookie);
pCP->pVTbl->Release(pCP);
pCPC->pVTbl->Release(pCPC);
```

`pSink` это объект клиента, который реализует `IEcoLab1Events`.

## Структура проекта

```text
/
├── AssemblyFiles   (Linux, Mac)
├── BuildFiles
├── DependenciesFiles
├── DesignFiles
├── HeaderFiles
├── SharedFiles
├── SourceFiles
└── UnitTestFiles
```

| Папка | Что лежит |
|---|---|
| `AssemblyFiles` | проекты Xcode, Makefile для Linux (Windows и EcoOS в лабораторной 3 не обновлялись) |
| `BuildFiles` | результаты сборки, в Git не хранятся |
| `DependenciesFiles` | не используется, Eco Framework подключается снаружи |
| `DesignFiles` | документация |
| `HeaderFiles` | внутренние заголовки компонентов, точки подключения и перечислителей, общий код `EcoPolyCommon.h` |
| `SharedFiles` | публичные интерфейсы и идентификаторы, в том числе `IEcoLab1Events.h` |
| `SourceFiles` | код компонентов, точка подключения и перечислители |
| `UnitTestFiles` | клиент, тесты алгоритмов и тест событий |

## Итого

- Поддерживается связь 1:1: один источник событий и не более одного одновременно подключённого приёмника.
- Одно событие, `OnIteration`. События начала и конца расчёта не реализованы.
- События отправляет только `EcoLab1` (Дюран–Кернер), Аберт–Эрлих и Лагерр их не отправляют.
- Компонент не потокобезопасный: подключать и отключать приёмника во время расчёта нельзя.
- Сборка и тесты проверены на macOS.
