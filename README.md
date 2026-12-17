# ini_file

Заголовочная библиотека C++20 для чтения, изменения и записи INI-файлов в духе
Windows API (`GetPrivateProfileString` / `WritePrivateProfileString`). Зависимостей
нет (GoogleTest нужен только тестам).

Автор и правообладатель — Vladislav Somov. Лицензии: [LICENSE](LICENSE)
(ini-file License) и [LICENSE-MIT](LICENSE-MIT) (MIT) — на выбор; для Conan Center
указана MIT.

```cpp
#include "ini_file/ini_file.h"

ini_file::IniFile config;
if (config.load("app.ini")) {
    const auto port = config.get_value<int>("server", "port");
    const auto host = config.get_value<std::string>("server", "host");
}

config.set_value("server", "port", 8080);
config.save();
```

## Состав

| Заголовок | Назначение |
| --- | --- |
| `ini_file/ini_file.h` | `IniFile` — файл: загрузка, типизированный доступ, сохранение |
| `ini_file/ini_document.h` | `IniDocument` — содержимое: секции и параметры |
| `ini_file/ini_parser.h` | `parse_ini`, `ParseOptions` — разбор текста |
| `ini_file/ini_writer.h` | `write_ini`, `to_ini_text` — запись документа |
| `ini_file/ini_value.h` | `parse_value<T>`, `format_value` — преобразование значений |
| `ini_file/ini_syntax.h` | обрезка пробелов, снятие кавычек (внутренний модуль) |
| `ini_file/name_map.h` | `NameMap` — порядок добавления и поиск без учёта регистра ASCII |

## Совместимость с Windows INI

`ParseOptions` по умолчанию воспроизводят поведение `GetPrivateProfileString`:

| Правило | По умолчанию |
| --- | --- |
| Комментарий | только строка с `;` (допускаются пробелы/табуляция перед `;`) |
| `#` | не комментарий; строка `#key=value` — параметр |
| Комментарий в конце строки | нет; `pepsi=diet ;gag` читается целиком |
| Имена секций и параметров | без учёта регистра ASCII-букв; значение — с тем регистром, что в файле |
| Повтор секции или параметра | действует первое вхождение; остальное в `get_parse_issues()` |
| Текст после `]` в `[секция]…` | игнорируется |
| Параметры до первой `[секции]` | игнорируются (как в Windows API) |
| Кавычки вокруг значения | одна пара `"…"` или `'…'` снимается при чтении |
| Обрезка | пробелы и табуляция вокруг имён и значений |
| Перевод строки | `\n`, `\r\n`, одиночный `\r`; ведущий BOM UTF-8 игнорируется |

Расширения (включаются в `ParseOptions`):

- `accept_parameters_outside_sections` — читать параметры до первой секции (как в POSIX-диалектах);
- `allow_inline_comments` — отбрасывать `;` / `#` после пробела в значении;
- `hash_comments` — считать `#` началом комментария на отдельной строке;
- `duplicates = LastWins` — последнее вхождение заменяет прежнее.

Программно параметры «вне секций» адресуются пустым именем секции
(`get_value("", "key")`), даже если из файла они не читаются.

## Типизированные значения

`get_value<T>` возвращает `std::nullopt`, если параметра нет или текст не является
значением `T`. Преобразование строгое (не как у Windows API, где всё — строка).

| Тип | Формат |
| --- | --- |
| `std::string` | как есть |
| `bool` | `true/yes/on/1`, `false/no/off/0`, без учёта регистра |
| целые | десятичные, `+`/`-`; переполнение типа — не значение |
| `float`, `double` | десятичные и с порядком; `nan` и `inf` — не значения |
| `enum` | числовое значение базового типа |

## Запись

- Секции и параметры пишутся в порядке добавления; значение в двойных кавычках, если
  без них при чтении оно изменилось бы (пробелы по краям, кавычки, «хвост» с `;` после пробела).
- `save` пишет во временный файл `<имя>.tmp` и атомарно заменяет целевой.
- Сохранение переписывает файл целиком: комментарии и порядок строк исходника не сохраняются.

## Сборка и тесты

```powershell
conan install . -pr:h <профиль> -pr:b <профиль> -of build --build=missing
cmake --preset conan-default
cmake --build --preset conan-debug
ctest --test-dir build/build -C Debug --output-on-failure
```

Полная проверка пакета: `conan create . -pr <профиль>`.