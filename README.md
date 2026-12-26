# Litematic_V7_To_V6
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus)](https://github.com/search?q=repo%3Achenjunfu2%2FLitematic_V7_To_V6++language%3AC%2B%2B&type=code)
![Minecraft](https://img.shields.io/badge/Minecraft-000000?&color=555555&logo=data:image%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0iIzdEQkUzQyIgZD0iTTIgNi41IDEyIDFsMTAgNS41LTEwIDUuNkwyIDYuNVoiLz48cGF0aCBmaWxsPSIjNUI5RTMyIiBkPSJtMiA2LjUgMy4xLTEuNyAyLjIgMS4yIDIuMS0xLjJMMTIgNi41IDguOSA4LjIgNi44IDcgNC41IDguMiAyIDd2LS41WiIvPjxwYXRoIGZpbGw9IiM2QjQzMjgiIGQ9Ik0yIDcgMTIgMTIuMVYyM0wyIDE3LjVWN1oiLz48cGF0aCBmaWxsPSIjOEI1QTM1IiBkPSJtMiA3IDEwIDUuMXYyLjFMMiA5LjFWN1oiLz48cGF0aCBmaWxsPSIjQTY2QTNCIiBkPSJNMTIgMTIuMSAyMiA2LjV2MTFMMTIgMjNWMTIuMVoiLz48cGF0aCBmaWxsPSIjNkI0MzI4IiBkPSJtMTIgMTIuMSAxMC01LjZ2Mi4xbC0xMCA1LjZ2LTIuMVoiLz48cGF0aCBmaWxsPSIjNEQ4QzJGIiBkPSJtMiA2LjUgMy4xLTEuNyAyLjIgMS4yIDIuMS0xLjJMMTIgNi41IDguOSA4LjIgNi44IDcgNC41IDguMiAyIDd2LS41WiIvPjxwYXRoIGZpbGw9IiM1QjNBMjUiIGQ9Ik00IDExLjEgNiAxMi4ydjJMNCAxMy4xdi0yWm00IDIuMSAyIDEuMXYybC0yLTEuMXYtMlptLTQgMi4xIDIgMS4xdjJsLTItMS4xdi0yWiIvPjxwYXRoIGZpbGw9IiM4MDUxMkQiIGQ9Im0xNCAxMy4yIDItMS4xdjJsLTIgMS4xdi0yWm00LTIuMiAyLTEuMXYybC0yIDEuMXYtMlptLTQgNi40IDItMS4xdjJsLTIgMS4xdi0yWiIvPjwvc3ZnPg==)
[![GitHub Releases](https://shields.io/github/v/release/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/releases/latest)
[![GitHub Releases downloads](https://shields.io/github/downloads/chenjunfu2/Litematic_V7_To_V6/total)](https://github.com/chenjunfu2/Litematic_V7_To_V6/releases)
[![Last Commit](https://img.shields.io/github/last-commit/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/commits/)
[![License](https://img.shields.io/github/license/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/blob/master/LICENSE)
[![GitHub Repo stars](https://shields.io/github/stars/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/)
  
![Windows](https://img.shields.io/badge/Windows-000000?&color=555555&logo=data:image%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0iIzAwNzhENiIgZD0iTTEgMy4yIDEwLjggMS45VjExSDFWMy4yWm0xMS0xLjVMMjMgMHYxMUgxMlYxLjdaTTEgMTNoOS44djkuMUwxIDIwLjhWMTNabTExIDBoMTF2MTFsLTExLTEuNVYxM1oiLz48L3N2Zz4%3D)
![Linux](https://img.shields.io/badge/Linux-000000?&color=555555&logo=linux)
![macOS](https://img.shields.io/badge/macOS-000000?&color=555555&logo=apple)
![Android](https://img.shields.io/badge/Android-000000?&color=555555&logo=android)
  
\[简体中文 🇨🇳\] &nbsp;|&nbsp; [\[English 🇬🇧\]](README_EN.md)

本工具在尽可能 **保留方块、方块实体、实体等数据** 的情况下，以**映射数据**的方式降低投影原理图的数据版本(或称之为投影降级)，  
将投影原理图 **从 V7(MC1.20.5+) 转换到 V6(MC1.20.4-)** ，使得**旧版MC**可以在**尽量少数据损失**的情况下打开**新版MC**的投影原理图。  
  
> [!WARNING]  
> 由于不同 Minecraft/Litematica 版本之间存在数据格式差异，**不保证所有新版本数据都能够在旧版本中完全保留或正常使用**。  
> (我说实话，投影里低版本没有的东西，粘贴它你只能得到一个[`滚木`](不存在的东西你点啥呢？))  
  
> [!TIP]  
> **建议始终保留原始投影原理图文件，不要在获得转换结果后删除原文件。**  
> 如果未来程序修复Bug、改进转换逻辑，保留原始文件可以重新转换以获得更好的效果。  
> (总之就是你要用低版本的投影，那转换的源投影就别删。要我说投影才几KB，你硬盘如果连这个都放不下的话，不如删点片吧。当然如果你就是要删，不删就**会死**，那我也不拦你)  
  
## 项目说明
这是一个离线转换工具，不依赖**任何 `Minecraft` 相关环境**。  
项目主要使用 `C++` 编写，并支持跨平台构建。  
  
> 什么什么？为什么不用那**伟大而又安全的总是重写一切的社区小鬼到处跳脸的全身上下一堆借用检查器编译时间巨长占用硬盘巨大的无敌 [`Rust`](https://cubk.cn/rust/)**？  
> 劳资用的顺手爱用 `C++` 怎么你了？有种你不用 **[溜溜梅](https://zh.wikipedia.org/zh-cn/%E5%A4%A7%E5%9E%8B%E8%AF%AD%E8%A8%80%E6%A8%A1%E5%9E%8B)** 给项目重写一遍，我算你狠。  
  
### 关于AI
项目几乎 `95%` 以上**代码**由**人类手工**完成，其余 `5%` 以下**代码**由**人类要求AI**并**审核修改**后完成，项目**不允许**任何自动化Agent**直接修改**，注释、分析、Review等非直接代码内容**不计入**AI率。  
  
> （古法手搓，你，值得拥有！）  
> （自动化的 Agent 才受大众喜爱，你的硬核手搓根本没技巧）  
> （需要明确的是，使用了AI并不意味着整个过程或全部内容都由AI完成，也不能据此认定人工参与、修改或独立完成的部分不存在。仅凭AI的参与这一事实，并不足以判断其在整个工作流程中所占的比重，更不能将局部使用AI等同于完全依赖AI。）  
  
## 使用方法
### 输入方式
转换器可以**一次性**转换**一个**或**多个**投影原理图文件。  
  
**在windows系统中：**  
> [!NOTE]  
> 将一个或多个需要降低数据版本的投影原理图文件，拖拽到程序上，然后松开。  
> *（当然你也可以在 Windows 中使用 Unix 的方式喵~）*  
> 
> **特别注意！！！**是拖拽**投影原理图文件**到**程序文件上**，显示为用xxx（程序名称）打开！  
> **绝对不是**启动程序后把**投影原理图文件**拖拽到**程序窗口**里！（谁™教你的？）  
> 不要再因为这种**奇怪的问题**给我报程序不工作的BUG了！（人类要完蛋了！）  
  
**在Unix系统中：**  
> [!NOTE]  
> 将一个或多个需要降低数据版本的投影原理图文件，作为启动命令参数传递，并执行。
> 
> - 单个文件
>   ```text
>   ./Litematic_V7_To_V6 <your_schematic>.litematic
>   ```
> - 多个文件
>   ```text
>   ./Litematic_V7_To_V6 <your_schematic_1>.litematic <your_schematic_2>.litematic ...
>   ```
  
### 输出方式
生成的文件会保存在输入文件所在的**同一目录**中。  
  
文件名格式：   
`<原文件名>_V6_[<时间戳(毫秒)>].<原扩展名>`  
  
例如：  
`example.litematic` **->** `example_V6_[1788703616542].litematic`  
  
> [!IMPORTANT]  
> **程序不会修改或覆盖原始文件**：输出始终带有特殊后缀，理论不可能与输入重名。  
> 写入前程序会检查并寻找未被占用的文件名，正常情况下不会覆盖已有的转换结果。  
> 注意：该检查并非原子操作，理论上仍可能被覆盖（比如多进程同时转换同一文件时出现竞态条件）。  
> 若连续10次文件名都被占用，程序会报错并放弃该文件，在稍后重试即可。  
  
## 跨平台
本项目使用[Github CI](../../actions)自动完成跨平台构建  
请在[Releases](../../releases)页面中下载所需平台的编译产物  
  
## 实现与依赖
本项目代码参考了[Litematica](https://github.com/sakura-ryoko/litematica)的部分代码  
使用的NBT库为：[NBT_CPP](https://github.com/chenjunfu2/NBT_CPP)  
其它库依赖：[zlib](https://github.com/madler/zlib)和[xxhash](https://github.com/Cyan4973/xxHash)  
  
## 1.20.x Mod版本
本项目的[JNI版本](https://github.com/chenjunfu2/Litematic_V7_To_V6_DynamicLibrary)还作为[litematica-extra](https://github.com/shuangshun/litematica-extra)的JNI库。  
项目主要开发在当前仓库，JNI版本同步会较慢，甚至可能因为我**健忘**导致根本没同步（如果可以的话记得提醒我）。  
  
------------------------------------------------------------------------------------------  
  
## Star History
[![Star History Chart](https://api.star-history.com/image?repos=chenjunfu2/Litematic_V7_To_V6&type=date&legend=top-left)](https://www.star-history.com/?repos=chenjunfu2%2FLitematic_V7_To_V6&type=date&legend=top-left)  
  
