# Рецепт Conan Center для `ini_file`

Пакет в **Conan Center** появляется не загрузкой бинарника, а **pull request** в
[conan-io/conan-center-index](https://github.com/conan-io/conan-center-index).
После merge рецепта пакет доступен как `ini_file/1.0.0` с remote `conancenter`.

## Что нужно до PR

1. **Публичный git** с тегом **`v1.0.0`** (архив GitHub GitLab не менее официальный
   релиз для `conandata.yml`).
2. В корне репозитория: **`LICENSE`**, **`LICENSE-MIT`**, каталог **`include/ini_file/`**.
3. **Актуальный `sha256`** архива тега в `recipes/ini_file/all/conandata.yml`
   (после любого изменения тега пересчитать).
4. Fork **conan-center-index**, ветка от `master`.

## Пересчёт sha256 (GitHub)

```powershell
$url = "https://github.com/<owner>/ini-file/archive/refs/tags/v1.0.0.tar.gz"
Invoke-WebRequest -Uri $url -OutFile ini-file-v1.0.0.tar.gz
(Get-FileHash ini-file-v1.0.0.tar.gz -Algorithm SHA256).Hash.ToLower()
```

Подставь `<owner>` (основной GitHub-логин после transfer).

## Проверка рецепта локально

```powershell
cd contrib\conan-center-index\recipes\ini_file\all
conan create . --name=ini_file --version=1.0.0
```

Успех: в конце выполняется `test_package`.

## Публикация PR

1. Скопировать папку `recipes/ini_file` из этого каталога в корень fork:
   `recipes/ini_file/`.
2. В `conanfile.py` рецепта проверить `homepage` (URL репозитория).
3. Обновить `conandata.yml` (`url` + `sha256`) под финальный owner и тег.
4. Commit, push, PR в `conan-io/conan-center-index`.
5. Дождаться зелёного CI и ревью мейнтейнеров (обычно дни–недели).

## Потребление после merge

```python
self.requires("ini_file/1.0.0")
```

```powershell
conan remote list   # conancenter -> https://center2.conan.io
```

Лицензия в рецепте CCI: **MIT** (файл `LICENSE-MIT`); полный текст «ini-file License»
остаётся в `LICENSE` upstream.