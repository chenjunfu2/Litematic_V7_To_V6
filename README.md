# Litematic_V7_To_V6
[![GitHub Releases](https://shields.io/github/v/release/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/releases)
[![GitHub Releases downloads](https://shields.io/github/downloads/chenjunfu2/Litematic_V7_To_V6/total)](https://github.com/chenjunfu2/Litematic_V7_To_V6/releases)
[![GitHub Repo stars](https://shields.io/github/stars/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/)  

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
> **程序在任何情况下都不会覆盖原始文件，也不会覆盖任何已有的转换结果。**  
> 程序会自动使用毫秒级时间戳生成并检查文件名。  
> 若发生极端冲突（重试 10 次仍失败），请检查目录文件是否过多或更换路径重试。  
  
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
  