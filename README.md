# 云轨擂台 · SkyRivet

**1.1.0（2）** · Cocos2d-x 4.0 · Box2D · C++14 · Android / iPhone

把一台战车调到能打赢下一场。试着把前轮换小、将冲击锤降到低位，观察它能否挑起对手。三间车库分别保留配置，适合同时试验近战、远射和重装方案。

![装配台](Preview/iPhone.png)

## 第一次玩

1. 打开顶部的补给箱。每箱给三张蓝图，其中一张一定对应当前武器。
2. 点战车或装配台选择部位。可以点选零件，也可以把零件拖到战车上。武器页底部能选择低、中、高挂点。
3. 进入巡回赛并选一站。侦察页会显示双方配置，可以先回车库改装。出战后自动驾驶，左下角暂停，右下角切换 1× 和 2×。
4. 战后查看命中次数、输出和剩余耐久。回放使用本场双方的初始配置重新模拟，不会再次结算。返回车库后，在工坊强化零件或升级三套车共享的核心。

![云轨联赛](Preview/League.png)

## 玩法

| 模式 | 目标 | 奖励 |
| --- | --- | --- |
| 巡回赛 | 依次挑战 12 站，第 2、3、4 站可解锁双管速射、维修舱和掀翻铲 | 首胜 90 金币起，每站增加 15，另加 1 箱补给 |
| 快速对战 | 按本地积分匹配电脑车，花 10 金币可更换对手 | 每两胜 1 箱，连胜时单场加分从 20 提高到 40，失败最多扣 10 分 |
| 云轨联赛 | 5 组，每组从 3 名选手里击败任意 2 人，再击败守关车 | 每名选手首胜给金币，晋级另加 120 金币和 2 箱补给 |

这是离线单人游戏。所有对手在本机生成，积分和战绩仅保存在本机。没有真人匹配、账号后端、公会、聊天、广告、付费交易或云同步。背景、美术与驾驶员为本项目原创。碰撞、射击和装配短音效由 Sound 生成，可在车库关闭。

### 装配与战斗

- 3 个底盘、前后轮各 3 种、5 款武器、3 个挂点及 3 件辅助装置或空挂架。全部解锁后，扣除超过功率上限的组合，共有 1,377 种可用装配。等级不计入组合数。
- 飞梭、巡航艇、重装堡垒的功率上限分别为 9、11、13。轮径差会改变俯仰角。旋风锯适合持续接触，冲击锤击退，掀翻铲提供向上冲量，两款远程武器有不同的发射频率和后坐力。
- 护盾先抵消伤害，喷口周期性加速，维修舱每三秒恢复耐久。所有装置自动触发。战车翻覆后会扶正，长时间叠在一起会脱困，相互越过后掉头。12 秒后轨道逐渐收窄且伤害翻倍，20 秒时按剩余耐久判胜，相等则平局。
- 每件零件可强化 5 次。第 n 次消耗 n 张同类蓝图和 30n 金币。回收 1 张蓝图得 1 份粉末，2 份可合成一张指定蓝图。若还未通过对应关卡且零件未强化，会保留维持解锁所需的最后一张蓝图。核心最高 Lv.11。
- 旧版覆盖安装会把原先的轮组同步到第一间车库的前后轮，并导入金币、胜场、核心等级和关卡进度。卸载应用会清除本地存档。

![对战](Preview/Battle.png)

## 构建与安装

在项目根目录执行。仓库包含两端需要的引擎源码、依赖、Gradle Wrapper 和资源，不需要安装 cocos 命令行。两端使用同一标识 `studio.skyrivet.game`。构建目录和安装包默认不提交。

### Android

用 Android Studio 打开 `android/`。本机工具链为 JDK 21、Gradle 8.14.3、AGP 8.11.1、Android SDK / Build Tools 36、NDK 28.2.13676358、CMake 3.22.1。命令行默认使用 macOS SDK 路径，也可以设置 JAVA_HOME 和 ANDROID_HOME。

```sh
./tools/android.sh
```

- `dist/SkyRivet-Android.apk` 是调试签名的测试包，适用于 Android 7.0 及以上 arm64-v8a 设备。
- `dist/SkyRivet-Android-unsigned.aab` 为 Release Bundle，需使用自己的上传密钥签名才能提交商店。

### iOS

使用 Xcode、Python 3、CMake 3.22.1。最低系统为 iOS 15.0。双击 `tools/试玩.command` 可以在 Apple Silicon Mac 上启动已安装的 iPhone 模拟器，首次运行会按需构建。脚本也支持从 dist 中的模拟器 ZIP 启动。

```sh
./tools/ios.sh iphonesimulator
./tools/ios.sh iphoneos
```

生成的 Xcode 工程位于 `build/iphonesimulator/SkyRivet.xcodeproj` 和 `build/iphoneos/SkyRivet.xcodeproj`。工程由 CMake 生成，修改工程配置请编辑 CMakeLists.txt，移动项目后重新生成。模拟器使用 tools/simlibs.py 在 build/simlibs 下生成独立 arm64 兼容库副本，仅处理旧版静态库对象的平台标记，真机始终链接原始 iOS 库。

- `dist/SkyRivet-Simulator-arm64.zip` 解压后将 .app 拖入已启动的 iPhone 模拟器。
- `dist/SkyRivet-iOS-unsigned.ipa` 是未签名归档，不能直接安装。
- `dist/SkyRivet-iOS-development.ipa` 仅在明确指定团队时生成。须在本机已有与包名和该团队匹配的开发证书、私钥及描述文件。仅适用于描述文件登记的设备，不能用作 TestFlight 或商店发行包。该文件含描述文件，请勿公开分发。

```sh
SKYRIVET_SIGN_TEAM="你的开发团队名称或 ID" ./tools/ios.sh iphoneos
```

也可在 Xcode 的 SkyRivet 目标中选择自己的 Team 和唯一 Bundle ID 后直接运行。

### 维护与验收

| 路径 | 职责 |
| --- | --- |
| Classes/Career.cpp | 装配、功率、奖励、成长、联赛与存档编解码 |
| Classes/Battle.cpp | 每秒 120 步的刚体模拟、碰撞、悬挂、弹道与装置 |
| Classes/Game.cpp、GameUI.h | 输入、场景、存档、声音及通用绘制 |
| Classes/Garage.cpp、Events.cpp、Race.cpp | 车库、工坊、选赛、侦察、战斗和结算界面 |
| tools/art.cjs | 矢量原稿与 PNG 生成脚本，重新绘制需 Node.js 和 sharp，正常构建无需安装 |
| vendor/cocos2d/licenses | 引擎和第三方许可 |

```sh
./tools/test.sh
python3 tools/verify_packages.py --signed
python3 tools/source.py
```

测试脚本使用 macOS x86_64 的 Box2D 库，Apple Silicon 需 Rosetta。回归集覆盖 12 × 27 场巡回赛、20 × 108 场联赛、1,377 场全配置抽测，共 3,861 场，另测开箱、融合、回收、保存恢复、掉头和回放一致性。每个固定对手在其测试配置中至少有一个胜解。验证包时如未生成开发 IPA，可省略 `--signed`。源码归档位于 `dist/SkyRivet-Source.zip`，不包含构建缓存、安装包及签名材料。

此次验证覆盖 Android 模拟器上的覆盖升级、装配、开箱、融合、三种比赛、回放和重启，以及 iPhone 模拟器启动与横屏布局。未使用实体手机验证性能或安装。

[玩法调研与实现边界](PLAYTEST.md) · [工坊](Preview/Workshop.png) · [武器挂点](Preview/Weapons.png) · [赛前侦察](Preview/Scout.png)
