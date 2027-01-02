# DOClient

Неофициальный клиент на базе **DDNet 20.3** с набором удобств для игры и войн.

> База — чистый [DDNet](https://github.com/ddnet/ddnet) 20.3.  
> Это клиент DOClient на движке DDNet; проект не связан с DDNet и FoxNet/Entity Client.  
> Лицензия та же (см. [license.txt](license.txt)).

## Что добавлено

- **Вкладка DOClient** в настройках: «Настройки» / «Визуал» / «Список войн»
- **Shared Gunpacks** — обмен текстурами, эмоциями и частицами между игроками DOClient
- **Auto Reply** — автоответ при пинге (в свёрнутом окне и для замьюченных)
- **Frozen Tee HUD** — счётчик и панель замороженных тимов, оповещение `Last!`
- **Tile Outlines** — обводка `freeze`, `unfreeze`, `solid`, `tele`, `kill`
- **Warlist+** — префиксы в чате, спектаторе и браузере серверов; фильтр для Frozen HUD
- **Tee Trails** — след за ти
- **Rainbow** — радужные ти, крюк и оружие
- **Chat Bubbles** — пузыри чата над игроками
- **dobinds** — бинды (`jump left/right`, `pseudofly`, `deepfly`, `45°`, маленькая сенса, маркеры телепорта и финиша)
- **Edge Info**, **SpectateYou**, **Swap Timer**, теги клиентов, быстрый инпут, фейк-пинг, перевод чата, анимации интерфейса

## Сборка (Windows, Visual Studio 2022)

```bat
cmake -B build -G "Visual Studio 17 2022" -DVULKAN=OFF
cmake --build build --config Release --target game-client
```

Готовый билд: `build\Release\DDNet.exe`.

## Релизы

Готовые сборки: [Releases](https://github.com/DanilOrig/DOClient/releases) — архив `DOClient-win64.zip` (exe + DLL + data).

---

# DOClient

An unofficial client based on **DDNet 20.3** with quality-of-life features for gameplay and wars.

> Base — clean [DDNet](https://github.com/ddnet/ddnet) 20.3.  
> This is the DOClient variant on the DDNet engine; not affiliated with DDNet or FoxNet/Entity Client.  
> Same license (see [license.txt](license.txt)).

## Added features

- **DOClient settings tab**: Settings / Visual / War list
- **Shared Gunpacks** — sharing textures, emoticons and particles between DOClient players
- **Auto Reply** — automatic replies to pings (when tabbed out, and to muted players)
- **Frozen Tee HUD** — counter and panel of frozen teammates, `Last!` alert
- **Tile Outlines** — outlines for `freeze`, `unfreeze`, `solid`, `tele`, `kill` tiles
- **Warlist+** — prefixes in chat, spectate menu and server browser; Frozen HUD group filter
- **Tee Trails** — tee trail
- **Rainbow** — rainbow tees, hook and weapons
- **Chat Bubbles** — chat bubbles above players
- **dobinds** — binds (`jump left/right`, `pseudofly`, `deepfly`, `45°`, small sensitivity, teleport/finish markers)
- **Edge Info**, **SpectateYou**, **Swap Timer**, client tags, fast input, fake ping, chat translation, UI animations

## Build (Windows, Visual Studio 2022)

```bat
cmake -B build -G "Visual Studio 17 2022" -DVULKAN=OFF
cmake --build build --config Release --target game-client
```

Binary: `build\Release\DDNet.exe`.

## Releases

Downloads: [Releases](https://github.com/DanilOrig/DOClient/releases) — `DOClient-win64.zip` archive (exe + DLL + data).
