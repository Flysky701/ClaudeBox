<div align="center">

<img src="docs/logo.svg" width="96" alt="ClaudeBox Logo">

# ClaudeBox

**面向 Android 14–16（ARM64）的免 Root 本机隔离容器**

简体中文 | [English](README_EN.md)

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](https://github.com/Flysky701/ClaudeBox/blob/main/LICENSE)
[![Release](https://img.shields.io/badge/Release-v1.0.0--rc.1-D97757.svg)](https://github.com/Flysky701/ClaudeBox/releases/latest)
[![Platform](https://img.shields.io/badge/Android%2014%E2%80%9316%20%C2%B7%20ARM64-2B7A57.svg)](https://github.com/Flysky701/ClaudeBox)
[![No Root](https://img.shields.io/badge/No%20Root-4B5563.svg)](https://github.com/Flysky701/ClaudeBox)

<br>

[![立即下载 APK](https://img.shields.io/badge/%E7%AB%8B%E5%8D%B3%E4%B8%8B%E8%BD%BD-ClaudeBox%20ARM64%20APK-D97757?style=for-the-badge&logo=android&logoColor=white)](https://github.com/Flysky701/ClaudeBox/releases/latest/download/ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk)
[![GitHub Releases](https://img.shields.io/badge/Releases-%E6%9F%A5%E7%9C%8B%E5%8F%91%E5%B8%83%E9%A1%B5-1C1B19?style=for-the-badge&logo=github&logoColor=white)](https://github.com/Flysky701/ClaudeBox/releases/latest)

</div>

ClaudeBox 是一个从公开源码独立构建的 Android 本机隔离容器，当前版本为 `1.0.0-rc.1`（`versionCode = 10001`），应用 ID 为 `io.github.flysky701.claudebox`，自检探针包名为 `io.github.flysky701.claudebox.preflightprobe`。项目完整对应源码依据 GNU GPL v3.0 协议分发。

> [!IMPORTANT]
> **独立开源与非隶属声明**
> - ClaudeBox 为独立开源项目，与 Anthropic、Google 或任何闭源商业虚拟容器软件均无隶属、合作或背书关系，相关商标归各自权利人所有。
> - 本仓库与构建生成的安装包**绝不分发** Google Play、Claude 等任何专有 APK；上述应用须由设备所有者自行获取并导入。
> - 构建引入的开源组件（`microG Services`、`ByteHook`、`ShadowHook`）均锁定版本并校验 SHA-256（见 [bundle.lock.json](bundle.lock.json) 与 [rebuild.py](rebuild.py)）。
> - 受容器兼容机制影响，应用采用 `targetSdk = 28` 并使用原生 PLT/Inline Hook 与进程隔离技术，部分系统安全管家或 Play Protect 可能产生误报；来宾与宿主共用同一 Android 应用沙箱与 UID，隔离能力限于该沙箱边界。详情请参阅 [SECURITY.md](SECURITY.md)。

---

## 下载与安装

- **直接下载已签名 APK（ARM64，下载即装）**：[`ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk`](https://github.com/Flysky701/ClaudeBox/releases/latest/download/ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk)
- **查看发布说明与历史版本**：[GitHub Releases (Latest)](https://github.com/Flysky701/ClaudeBox/releases/latest)
- **校验信息（`v1.0.0-rc.1`）**：
  - APK SHA-256：`bae1ae7d7a91fe19475459d830c036a345dcc092e164ff2f10cd804136c0d4c3`
  - 官方发布签名证书 SHA-256：`2a93932abd69c992e3f3977c4f88e6c5ac2f74559e1f266e26d6430b2ed7d223`
- 如设备此前装过自签或调试版，请先卸载旧签名包再安装；后续官方版本将沿用同一发布签名支持直接覆盖升级。如需自行审计编译，见文末 [从源码构建](#从源码构建)。

---

## 核心能力

- **VPN 强绑定与出口 IPv4 锁定（Fail-Closed）**
  - 来宾进程的默认网络连接与系统 DNS 强制绑定至当前活跃 VPN；VPN 断开或切换时立即终止受控来宾进程，断线保护独立于检查缓存始终生效。
  - 出口绑定经当前 VPN 向 `icanhazip.com` 或 `ipify` 核对公网 IPv4，并通过 `ipwho.is` 查询已核对地址的地区与时区；同时支持手动覆盖空间语言和时区。
  - 启动前自动检查敏感权限限制与 VPN 覆盖状态，检查缓存支持 `0–24` 小时可调（默认 `12` 小时，设为 `0` 即关闭缓存）。
- **四层隐私隔离栈（SIM / VPN / 时区 / WebView）**
  - 在 Java/Binder 框架层、Native PLT/Inline Hook 层、子进程 `LD_PRELOAD` 层与 Chromium WebView 层协同隐藏 SIM/运营商信息、净化网络与隧道网卡特征并统一空间时区。
  - 原生 VPN 接口过滤仅注册 `getifaddrs` Hook，在确认原始 `getifaddrs` 与 `freeifaddrs` 源自同一 `libc.so` 后才安全过滤隧道接口，不依赖单机型 `libc` 指纹样本。
  - 面向 Android 14–16（API 34–36）ARM64 多机型扩展，并在 Android 13+ 现代 Chromium WebView（156–158 及后续同构版本）上实现结构化时区监控与渲染器预热。
- **后台空间自检与宿主机阳性对照**
  - 内置从仓库源码编译并锁定 SHA-256 的独立自检探针（`io.github.flysky701.claudebox.preflightprobe`），于后台透明窗口中以串行会话运行，开始前自动停止上轮残留探针并清理回调与 WebView。
  - 将空间内实测结果与宿主机外部阳性对照比对，仅接受与本次会话 ID、探针版本及完整标记匹配的报告；探测期间若网络或系统环境变化则立即判定失败。
- **一键锁定版 microG 与应用校验导入**
  - 「一键配置 microG」自动校验并安装保留上游签名的锁定版 `microG Services`（开启设备注册与 Google Play 结算支持）。
  - 支持从设备已安装应用或本地文件导入 APK，完整兼容同版本原签名的 Claude ARM64 分包（Split APKs）及经官方签名校验的 Google Play；支持按名称或包名搜索，移除空间应用不影响设备宿主原应用。
- **零 AndroidX 极简原生界面与 R8 压缩**
  - 采用纯原生 Android View 与 Java 17 构建，Release 运行时完全移除 AndroidX、Material Components、toml4j 与 Gson，并启用 R8 代码压缩与资源压缩。
- **严格 APK 签名校验与容器加固**
  - Android 9 及以上（含 Android 14–16）统一以 `skipVerify = false` 执行 APK 内容签名验证，拒绝无有效签名的包；覆盖安装同包名应用时强制比对新旧签名，不匹配立即阻断。
  - 加固 `FileProvider` 路径与 Authority 校验、`UnixFileSystemHook` / `JniHook` 边界，以及探针与内置组件的复制前与安装后双重 SHA-256 校验。

---

## 四层隔离架构

```mermaid
flowchart TD
    Host["ClaudeBox 宿主容器 (io.github.flysky701.claudebox · No Root)"]
    Gate["启动门禁：敏感权限检查 + VPN 覆盖校验 + 出口 IPv4 绑定"]
    Probe["后台空间自检探针 (io.github.flysky701.claudebox.preflightprobe · 宿主机外部阳性对照)"]

    Host --> Gate
    Gate --> Probe
    Probe -->|"本轮会话通过 / 有效缓存命中"| GuestEnv

    subgraph GuestEnv["独立来宾运行空间 (ARM64 · Android 14–16)"]
        direction TB
        L1["L1 · Java / Binder 框架层 — SIM 电话接口屏蔽 · ConnectivityManager 净化 · Libcore.os 过滤 · 时区与语言绑定"]
        L2["L2 · Native PLT / Inline Hook 层 — libcage_privacy.so · ByteHook / ShadowHook · 属性拦截与 getifaddrs 隧道过滤"]
        L3["L3 · 子进程 LD_PRELOAD 层 — ChildPolicy · libcage_child_properties.so · 将 SIM 与时区策略延续至派生子进程"]
        L4["L4 · Chromium WebView 时区层 — WebViewTimezone 结构化定位 · 引擎启动前拦截时区广播并预热渲染器 (API 33+)"]
        Apps["空间来宾应用与服务 — 锁定版 microG Services · 签名校验 Google Play · Claude ARM64 分包"]

        L1 --> L2
        L2 --> L3
        L3 --> L4
        L4 --> Apps
    end

    Apps -->|"默认网络与 DNS 强制绑定"| VPN["活跃 VPN 隧道 (断开或切换即终止来宾进程)"]
```

---

## 快速上手

1. **准备环境**
   - 一台运行 **Android 14–16（ARM64 / `arm64-v8a`）** 的设备，无需 Root。
   - 从 [GitHub Releases](https://github.com/Flysky701/ClaudeBox/releases/latest) 直接下载已签名的 [`ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk`](https://github.com/Flysky701/ClaudeBox/releases/latest/download/ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk) 安装（或自行 [从源码构建](#从源码构建) 并签名安装）；保持不授予 ClaudeBox 电话等敏感权限。
   - 建议在系统 VPN 设置中同时开启 **「始终开启 VPN」** 与 **「屏蔽未使用 VPN 的连接」**，并确认 VPN 规则覆盖 `io.github.flysky701.claudebox`。
2. **连接 VPN 并绑定出口 IP**
   - 先启用可用 VPN，打开 ClaudeBox 进入 **「出口绑定」** 页面，核对当前公网 IPv4 并锁定出口地区与时区；如有需要，可手动覆盖空间语言和时区。
3. **一键配置 microG 与登录 Google 账号**
   - 在空间引导或设置中执行 **「一键配置 microG」**，等待校验并启用设备注册与 Google Play 结算兼容；完成后可在空间内登录 Google 账号。
4. **导入 Google Play 与 Claude**
   - 由设备所有者自行获取原版安装包，通过 ClaudeBox 的应用导入入口（从设备已安装应用或本地文件）导入经官方签名校验的 Google Play 以及同版本原签名的完整 Claude ARM64 分包。
5. **完成空间自检并启动 Claude**
   - 在首页或 **「启动自检」** 页面运行空间自检，确认权限限制、VPN 覆盖、出口绑定及隔离项全部通过后再启动 Claude。
   - 启动后，请在空间内的 Claude 中按官方登录页指引完成登录。

---

## 兼容性与验证边界

| 能力 / 模块 | 适用范围与门禁 | 当前状态与验证边界 |
| --- | --- | --- |
| **隐私隔离栈与子进程预加载** | Android 14–16（API 34–36）· ARM64 (`arm64-v8a`) | 已在 **Xiaomi 15 Pro（Android 16 / API 36，ARM64）** 上通过 4 层隐私隔离激活与 **16/16** 空间自检（开启语言/地区检查时 16/16，此前 15/15，0 崩溃）；**Android 14 / 15 及更多 OEM 机型待真机实测** |
| **Chromium WebView 时区隔离** | Android 13+（API 33+）· WebView 156–158+ | 已在 Xiaomi 15 Pro（Android 16）空间自检中通过 `webview.ARMED_BEFORE_ENGINE` 与网页时区检测（更新后首次冷检若出现首脚本时序偏移，重检即通过）；受现代 Chromium 独立渲染器异步通知机制限制，不同 WebView 版本与 OEM 设备仍需按设备实测 |
| **microG 声明签名兼容层** | Android 15+（API 35+） | 仅在空间内 `PackageManager` 响应中为经校验的 microG 提供声明兼容签名，不改动归档验证与存储；已在 Xiaomi 15 Pro（Android 16）通过一键配置 microG、Google 账号登录及 Claude Google 一键登录，**Android 15 及更多 OEM 机型待实测** |
| **Android 16 账户与 DroidGuard 兼容** | Android 16（API 36） | 包含 `MicrogNativeBinderCompat`、`MicrogKeystoreCompat`（恢复 AndroidKeyStore 平台算法）与空间账户桥接兼容；已在 **Xiaomi 15 Pro（Android 16）** 通过内置 `microG Services` 自动安装、一键配置（设备注册与 Play 结算兼容）、空间内 Google 账号登录及 Claude Google 一键登录端到端实测；**更多 OEM 机型待实测** |
| **应用导入与空间内 Play 下载** | 空间内 Google Play · Claude ARM64 分包 | 已在 Xiaomi 15 Pro（Android 16）验证官方单包 Google Play 导入及原版 Claude ARM64 分包（`.xapk`/`.apks`/`.zip`）导入与启动；**已知限制**：Android 16 空间内 Google Play 直接下载 Claude 可能受虚拟化 `JobScheduler` 约束停留在「保留中」，使用「添加应用 → 导入 Claude 分包」可直接安装 |
| **独立版本构建与端到端实测** | `1.0.0-rc.1` · `io.github.flysky701.claudebox` | 已完成干净源码构建（本地随机生成 `probe.p12` 签名自检探针，非字节级完全一致构建）、纯 Java 规则单测（17/17）与安全审计，并在 **Xiaomi 15 Pro（Android 16 / API 36，ARM64）** 完成冷安装、microG 配置、Google 账号登录、**16/16 空间自检**、Claude 分包导入与登录进入主对话页（0 崩溃）；**Android 14 / 15 与多 OEM 机型矩阵待实测** |
| **Claude Google 一键登录** | Google One-Tap / Play Integrity | 已在 **Xiaomi 15 Pro（Android 16）** 经 microG `IdentityCredentialApiService` 与 `GuestPendingActivity`（`uidMatches=true`）完成 `Continue with Google` 端到端登录进入 Claude 主对话页（Play 结算自动关联空间 Google 账号）；实际表现仍依赖设备与 Play Integrity 完整性校验环境，不同机型须分别实测 |
| **Google Play 真实结算** | 空间内签名校验 Google Play | 空间内 Play 结算已完成 Google 账号自动关联，**真实扣款与收据核销尚未实测** |

---

## 从源码构建

### 构建环境要求

- **Python** 3.12+
- **JDK** 17
- **Android SDK Platform** 36
- **Android SDK Build-Tools** 36.1.0
- **Android NDK** 27.0.12077973
- **Android SDK CMake** 3.31.6

### 执行构建

在仓库根目录运行以下命令（将占位符替换为本机工具目录）：

```bash
python rebuild.py --sdk <Android-SDK> --jdk <JDK-17>
```

常用参数说明：

- `--microg <APK>`：指定本地提前下载的锁定版本 microG Services APK，脚本仍会严格核对 `bundle.lock.json` 中的 SHA-256。
- `--privacy-deps <目录>`：指定本地已验证的 `libbytehook.so`、`libshadowhook.so` 与 `libshadowhook_nothing.so` 目录；脚本按 `rebuild.py` 中的 `PRIVACY_LIBS` 校验 SHA-256 与 ARM64 ELF 架构。默认构建或本地库缺失时，自动下载/读取官方 AAR，按 `PRIVACY_AARS` 校验 SHA-256 后提取 ARM64 库。详情见 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)。
- `--offline`：向 Gradle 传递 `--offline` 以复用本地依赖缓存。若需全流程离线构建，请同时配合 `--microg` 与 `--privacy-deps`（或预置对应缓存文件）。

构建完成后，未签名的 Release APK 输出于：

```text
app/build/outputs/apk/release/
```

安装前须使用自有密钥对 APK 进行签名；升级同一应用 ID（`io.github.flysky701.claudebox`）时须沿用原签名。

### 运行纯 Java 规则测试

[verification/CheckPolicyTest.java](verification/CheckPolicyTest.java) 无需 Android SDK 或真机，覆盖 `CheckPolicy.allowsLaunch` 的权限与 VPN 状态组合，以及 `CheckPolicy.reusable` 的 `0–24` 小时缓存边界、环境变化与设备重启场景。

> [!NOTE]
> 虽然对外应用 ID 为 `io.github.flysky701.claudebox`，但 `CheckPolicy.java` 与 `CheckPolicyTest.java` 的内部 Java 包路径保持为 `io.github.flysky701.opencage`。编译与执行时请使用与源码声明一致的全限定类名。

**Windows PowerShell：**

```powershell
$classes = Join-Path ([System.IO.Path]::GetTempPath()) ('claudebox-check-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $classes | Out-Null
javac -encoding UTF-8 -d $classes `
  app/src/main/java/io/github/flysky701/opencage/CheckPolicy.java `
  verification/CheckPolicyTest.java
java -cp $classes io.github.flysky701.opencage.CheckPolicyTest
```

**Linux / macOS：**

```bash
classes=$(mktemp -d)
javac -encoding UTF-8 -d "$classes" \
  app/src/main/java/io/github/flysky701/opencage/CheckPolicy.java \
  verification/CheckPolicyTest.java
java -cp "$classes" io.github.flysky701.opencage.CheckPolicyTest
```

---

## 安全、第三方声明与许可证

- **安全边界与漏洞反馈**：请参阅 [SECURITY.md](SECURITY.md)（包含隔离边界、构建输入校验、APK 签名验证、`BinderHook` `@CriticalNative` 零 JNI 通道与私密漏洞报告方式）。
- **第三方组件与校验摘要**：请参阅 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) 与内置声明 [app/src/main/assets/bundle/NOTICE.txt](app/src/main/assets/bundle/NOTICE.txt)。
- **开源许可证**：本项目依据 **GNU General Public License v3.0** 开源，全文见 [LICENSE](LICENSE)。
- **问题反馈**：一般功能建议与使用问题欢迎在 [GitHub Issues](https://github.com/Flysky701/ClaudeBox/issues) 提交；安全漏洞细节请遵循 [SECURITY.md](SECURITY.md) 通过私密渠道报告。
