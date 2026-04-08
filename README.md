# LeviLamina Mod Template

Reusable LeviLamina C++ template for mod authors.

What this template provides:

- Config bootstrap and default value fallback
- I18n loader (`lang/*.json`)
- Event registration skeleton
- Standard `load/enable/disable` lifecycle

## Quick Start

1. Create a repository from this template and clone it.
2. Initialize placeholders with the helper script:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\init-template.ps1 `
  -ModName "my-awesome-mod" `
  -Tooth "github.com/your-org/my-awesome-mod"
```

3. Update LeviLamina version in `xmake.lua` if needed.
4. Build:

```powershell
xmake f -y -p windows -a x64 -m release --target_type=server
xmake
```

Build output is generated under `bin/`.

`init-template.ps1` options:

- `-Namespace`: custom C++ namespace (default from `-ModName`)
- `-DisplayName`: mod display name (default from `-ModName`)
- `-Description`: `tooth.json` description text
- `-DryRun`: preview replacements without writing files

## Project Structure

- `src/mod/Entry.cpp`: lifecycle entrypoint
- `src/Event/EventRegistrar.cpp`: event register/unregister example
- `src/Config/Config.h`: config schema
- `src/Config/ConfigManager.cpp`: config load/save
- `src/I18n/I18n.cpp`: i18n load/lookup
- `lang/zh_CN.json` / `lang/en_US.json`: translations

## Default Config

On first run, `config/config.json` is auto-generated.
When new top-level fields are added in code, missing keys are appended automatically while preserving existing comments and current key order.

- `version`: config version
- `logLevel`: logger level
- `language`: active locale, e.g. `en_US`, `zh_CN`
- `exampleJoinMessageEnable`: example join message switch (default `false`)
- `exampleJoinLogEnable`: example join log switch (default `false`)
- `redstoneDimensions.overworld.enable`: whether Overworld redstone limiting is enabled
- `redstoneDimensions.overworld.intervalTicks`: Overworld evaluates once every N server ticks
- `redstoneDimensions.overworld.phaseOffset`: Overworld phase offset
- `redstoneDimensions.nether.*`: same settings for the Nether
- `redstoneDimensions.theEnd.*`: same settings for The End

## 红石刻配置说明

插件现在支持按维度分别限制红石运行频率，配置文件中的三个维度分别是：

- `overworld`: 主世界
- `nether`: 下界
- `theEnd`: 末地

配置示例：

```json
{
    "version": 3,
    "logLevel": "Info",
    "language": "zh_CN",
    "exampleJoinMessageEnable": false,
    "exampleJoinLogEnable": false,
    "redstoneDimensions": {
        "overworld": {
            "enable": true,
            "intervalTicks": 2,
            "activeTicks": 1,
            "phaseOffset": 0
        },
        "nether": {
            "enable": false,
            "intervalTicks": 1,
            "activeTicks": 1,
            "phaseOffset": 0
        },
        "theEnd": {
            "enable": true,
            "intervalTicks": 20,
            "activeTicks": 15,
            "phaseOffset": 0
        }
    }
}
```

字段解释：

- `enable`
  是否启用这个维度的红石限速。
  `true` 表示启用限速，`false` 表示这个维度完全不限制，按原版频率运行。

- `intervalTicks`
  一个统计周期的长度。
  插件会按 `CircuitSystem::evaluate` 的调用次数进行计数，可以简单理解成“按多少红石刻为一组来统计”。

- `activeTicks`
  在一个 `intervalTicks` 周期内，允许执行红石逻辑的次数。
  例如 `intervalTicks = 20`、`activeTicks = 15`，就是 20 刻里放行 15 刻。

- `phaseOffset`
  相位偏移，用来控制从第几次开始放行。
  一般保持 `0` 就够了，只有你想错开不同维度或不同方案的执行节奏时才需要改。

配置规则：

- `enable = false`
  不限速，红石按原版运行。

- `intervalTicks = 1`
  等同于不限速，每次 `evaluate` 都执行。

- `intervalTicks = 2` 且 `activeTicks = 1`
  红石约每 2 刻执行 1 刻，整体速度约变为原来的一半。

- `intervalTicks = 20` 且 `activeTicks = 15`
  红石 20 刻里执行 15 刻，属于较轻的限制，适合你说的“低程度限制”。

- `intervalTicks = 4` 且 `activeTicks = 1`
  红石约每 4 刻执行 1 刻，限制更强，高频机器会明显变慢。

- `activeTicks >= intervalTicks`
  等同于不限速。

- `activeTicks <= 0`
  该维度红石将完全不执行，一般不建议这样配。

- `phaseOffset`
  必须理解为“在一个周期里第几个计数点执行”。
  例如 `intervalTicks = 20`、`activeTicks = 15` 时：
  `phaseOffset = 0` 表示每 20 刻周期里，默认放行前 15 刻；
  `phaseOffset = 5` 表示把这个放行窗口整体往后错开 5 刻。

常见配置建议：

- 想轻度限制主世界高频红石：
  主世界设为 `enable=true, intervalTicks=20, activeTicks=15, phaseOffset=0`

- 想只限制主世界，不影响下界和末地：
  主世界设为 `20/15` 或 `10/7`，下界和末地设为 `enable=false`

- 想三个维度都限制，但强度不同：
  主世界 `20/15`，下界关闭，末地 `4/1`

- 不确定怎么调：
  先从 `intervalTicks = 20, activeTicks = 15` 开始，观察机器和服务器表现，再决定是否调成 `20/12`、`10/7` 或更强

注意：

- 这个插件是按 `CircuitSystem::evaluate` 的调用次数做限速，不是读取世界时间来算。
- `phaseOffset` 不会提升性能，它只影响“哪一次执行”，主要用于错开节奏。
- 如果你的服务器里有依赖高频红石的机器，`intervalTicks` 不要一开始设太大。

## 重载命令

插件提供管理员命令用于重载配置文件：

- `/redstonelimiter reload`
- `/rsl reload`

说明：

- 执行后会重新读取 `config/config.json`
- 配置格式写错时，命令会提示重载失败，原来的内存配置会继续使用
- 命令权限等级是 `Admin`

## Extend This Template

1. Add your listeners under `src/Event`.
2. Keep registration centralized in `EventRegistrar`.
3. Add config fields in `src/Config/Config.h`.
4. Add translation keys in `lang/*.json`.
5. Wire your modules in `Entry::enable()`.

## References

- LeviLamina docs: https://lamina.levimc.org/developer_guides/tutorials/create_your_first_mod/

## License

CC0-1.0 © LeviMC (LiteLDev)
