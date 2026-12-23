# 墨页 · Inkdisc

[English](./README.md) · **简体中文**

[![最新版本](https://img.shields.io/github/v/release/JackLiu56/Inkdisc?style=flat-square&color=166454)](https://github.com/JackLiu56/Inkdisc/releases/latest)
[![发布附件总下载量](https://img.shields.io/github/downloads/JackLiu56/Inkdisc/total?style=flat-square&color=316859)](https://github.com/JackLiu56/Inkdisc/releases)
[![GitHub 星标数](https://img.shields.io/github/stars/JackLiu56/Inkdisc?style=flat-square&color=a34429)](https://github.com/JackLiu56/Inkdisc/stargazers)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-Support%20my%20projects-yellow?logo=buymeacoffee)](https://www.buymeacoffee.com/jackliu56)

在 **飞傲 SNOWSKY DISC** 上，一边读书，一边听歌。墨页根据圆形屏幕的宽度逐行排版，自动记住阅读位置。切回书页或关闭屏幕后，音乐会继续播放。

**[下载 DISC 安装包](https://github.com/JackLiu56/Inkdisc/releases/latest)** · [英文使用指南](./inkdisc/User-Guide.txt) · [更新记录](./inkdisc/CHANGES.md) · [反馈问题](https://github.com/JackLiu56/Inkdisc/issues)

![墨页的圆屏阅读、字号与主题设置、音乐播放界面](./inkdisc/screenshots/Inkdisc-Cover-ZH.png)

## 安装到 DISC

请准备一台固件支持第三方应用的 SNOWSKY DISC 和一张可写入的 microSD（TF）卡。

1. 打开[最新发布页](https://github.com/JackLiu56/Inkdisc/releases/latest)，在 **Assets** 中下载文件名以 **`-TF.zip`** 结尾的安装包。`-source.zip` 和 GitHub 的 **Source code** 压缩包供自行编译使用。
2. 解压后，把 `apps/`、`Books/` 和 `Music/` 三个文件夹合并到 **TF 卡根目录**。从卡的根目录打开 `apps/inkdisc/`，确认里面有 `app.json`。
3. 把卡插入 DISC，在文件浏览器中打开 `apps/inkdisc/app.json`，确认安装。使用期间请保留 TF 卡。
4. 在主界面打开 **墨页**。可以先试读随附的英文短篇 [Please Hold](./inkdisc/assets/sample.txt)。如果菜单显示英文，点击书架右上角的 **中文** 即可切换。

**从旧版升级时**，先退出墨页，再覆盖应用目录中的同名文件。保留 `apps/inkdisc/data/`、自定义字体 `font.ttf` 和书籍，最后重新打开 `app.json` 完成安装。阅读进度和偏好设置保存在 `data/` 中。

## 边听边读

打开一本书，轻触页面中央，选择 **音乐**。选好歌曲后，点左上角的 **‹ 菜单**，再点 **继续**。这时可以用触屏翻页，用实体键控制音乐。

| 操作 | 触屏 | 实体键 |
| --- | --- | --- |
| 浏览书架或曲库 | 上下拖动，或点上下箭头一次翻四行 | 停止播放时按音量 + / − |
| 上一页 / 下一页 | 点屏幕左侧 / 右侧，或向右 / 向左滑动 | 停止播放时按音量 + / − |
| 打开阅读菜单 | 轻触页面中央 | 停止播放时按播放键 |
| 跳转到指定页 | 点阅读菜单中间的 **跳页**，输入页码，再点 **跳转** | — |
| 暂停 / 继续播放 | 在播放页点 **暂停** 或 **播放** | 播放或暂停时按播放键 |
| 调节音量 | 在播放页点 **−** 或 **+** | 播放或暂停时按音量键 |
| 息屏 / 唤醒 | 从书架或阅读菜单进入 **设置 → 自动息屏** | 短按电源键 |

暂停后，实体键仍然控制音乐。想用音量键翻页，请先在播放页点 **停止**。

## 功能一览

- **阅读** — 五档字号，米白、夜读、松青三种主题。自动保存进度，也可以按全书约 10% 的幅度前后跳转。
- **页码** — 点 **首页** 直接回到第 1 页。总页数显示为 **…** 时就可以输入页码，排版完成前也可以取消。更换字体或字号后，页码会重新计算。
- **书籍** — 把 `.txt` 文件放进 `Books/`，每本最大 12 MiB。推荐 UTF-8，也支持带字节顺序标记（BOM）的 UTF-16 和常见 GBK 文本。EPUB 和 PDF 请先转换为纯文本。
- **音乐** — 从 `Music/` 中选择本地 MP3、FLAC 或 WAV 文件。支持顺序播放、单曲循环、列表循环和随机播放。能读取歌曲时长时，可以拖动进度条定位。
- **声音** — 120 级音量，0 级静音。可选择高低数字增益、DRE 和六种 DAC 滤波器。
- **文件夹浏览** — 书架和曲库中的条目超过四项时，圆屏右侧的弧形滚动条会显示当前位置。上下轻扫后列表会沿惯性滚动，轻点一次即可停住，停下时自动对齐整行。返回上级会恢复刚才的浏览位置。在 **设置 → 动画效果** 中关闭菜单动画，可保留跟手拖动并取消惯性。
- **动画效果** — 在 **设置 → 动画效果** 中分别开关按键和菜单动画。点 **翻页动画** 可预览覆盖、平移和渐变，也可以关闭翻页动画。动画速度同时控制菜单切换和翻页。
- **屏幕亮度** — 在 **设置 → 屏幕亮度** 中拖动滑块或点 **− / +**，可在 5% 到 100% 之间调节。墨页会记住你的选择。选择 **跟随系统** 或正常退出时，屏幕会恢复到启动墨页时的亮度。
- **关于墨页** — 在 **设置 → 关于墨页** 中查看当前安装的版本，无需联网。
- **时间显示** — 所有页面顶部都以 24 小时制显示 DISC 系统时间，电量在右侧。翻页时两者保持原位，唤醒屏幕后立即刷新。
- **自动息屏** — 可选 30 秒、1 分钟、2 分钟、5 分钟、10 分钟或常亮，默认 2 分钟。

<details>
<summary><strong>展开查看九个功能界面</strong></summary>

![书架、正文、阅读设置、屏幕亮度、曲库、播放页、声音设置、数字增益和滤波器](./inkdisc/screenshots/Inkdisc-Overview-ZH.png)

![设置、动画开关与翻页预览](./inkdisc/screenshots/Inkdisc-Motion-ZH.png)

预览图使用示例书籍和曲目。顶部电量旁的绿色闪电表示正在充电，放电时电量降至 15% 或以下，电池图标会变红。

</details>

## 播放说明

**切到高增益前，请先调低音量。** 在相同的非零音量下，高增益比低增益少衰减 6 dB。切换增益时音量数字保持不变，两个耳机口使用同一条音量曲线。

墨页调用 DISC 固件自带的解码器，通过有线耳机口播放本地音乐。目前不支持蓝牙输出、USB 音频或在线串流。如果阅读正常但无法播放音乐，可以检查固件版本，并用一首 44.1 kHz 双声道 WAV 文件测试。

相邻歌曲采样率相同时，自动切歌会保持音频输出开启。可以用连续录制、分轨保存的 FLAC 或 WAV 专辑测试衔接效果。MP3 编码填充、采样率切换或存储卡读取延迟仍可能造成短暂停顿。

<details>
<summary><strong>音频实现与诊断</strong></summary>

解码线程将双声道 S32_LE 音频帧写入队列，另一个线程负责 PCM 输出和 DAC 控制。以 44.1 kHz 为例，应用请求 4 个周期，每个周期 882 帧，共约 80 毫秒。新开音频流时，应用会尽量预先准备约 40 毫秒的音频。自动衔接同采样率曲目时会复用当前输出。

如需查看 ALSA 混音器状态，请按[诊断文件说明](./inkdisc/tests/gain-check.txt)操作。这个可选功能只读取混音器状态，默认关闭。使用后请移除标记文件。

</details>

## 从源码编译

在 x86-64 电脑上使用 Linux 或 WSL 2，建议把两个仓库都放在 Linux 文件系统中。[DISC SDK](https://github.com/GoldMinerFangFish/snowsky_disc_third_party_application) 提供 MIPS 交叉编译器和依赖库。

```sh
cd ~
git clone https://github.com/GoldMinerFangFish/snowsky_disc_third_party_application.git
git clone https://github.com/JackLiu56/Inkdisc.git
cd Inkdisc
make -C inkdisc SDK_ROOT="$HOME/snowsky_disc_third_party_application" package
```

以上命令在仓库根目录执行，使用 [inkdisc/Makefile](./inkdisc/Makefile)。如果下载的是 `-source.zip`，解压后进入包含 `inkdisc/` 的目录，直接执行上面的 `make` 命令即可。

编译完成后，把 `inkdisc/build/tfcard/` **里面的内容** 复制到 TF 卡根目录。如果希望把输出放到与 `inkdisc/` 同级的新目录，在 make 命令中加上 `B=../Inkdisc-build`，安装文件就会生成在 `Inkdisc-build/tfcard/`。

<details>
<summary><strong>编译排错与音频测试</strong></summary>

如果 `cc1` 提示缺少 `libisl.so.19` 等动态库，在 SDK 目录中运行以下命令，检查并安装编译器所需的对应版本。

```sh
cd "$HOME/snowsky_disc_third_party_application"
LD_LIBRARY_PATH="$PWD/toolchain/usr/lib/x86_64-linux-gnu" ldd toolchain/usr/lib/gcc-cross/mipsel-linux-gnu/8/cc1
```

可以在 Windows 上运行[音频队列测试](./inkdisc/tests/queue_test.c)，检查音频帧是否连续。用 [WAV 生成脚本](./inkdisc/tests/gapless_pair.py) 可以生成两段首尾相接的音频，供 DISC 真机试听。[反馈问题](https://github.com/JackLiu56/Inkdisc/issues)时，请附上 DISC 固件版本、墨页版本、文件格式和复现步骤。

</details>

## 致谢

墨页是基于 DISC SDK 开发的第三方应用，使用了 LVGL、FreeType、lv_drivers 和 tinyalsa。相关声明见[第三方组件说明](./inkdisc/assets/licenses/)。系统字体和音频解码器由 DISC 固件提供。

[源码结构、编译与测试（英文）](./inkdisc/DEVELOPMENT.md)
