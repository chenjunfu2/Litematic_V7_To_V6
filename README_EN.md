# Litematic_V7_To_V6
[![GitHub Releases](https://shields.io/github/v/release/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/releases)
[![GitHub Releases downloads](https://shields.io/github/downloads/chenjunfu2/Litematic_V7_To_V6/total)](https://github.com/chenjunfu2/Litematic_V7_To_V6/releases)
[![GitHub Repo stars](https://shields.io/github/stars/chenjunfu2/Litematic_V7_To_V6)](https://github.com/chenjunfu2/Litematic_V7_To_V6/)  

[\[简体中文 🇨🇳\]](README.md) &nbsp;|&nbsp; \[English 🇬🇧\]

This tool lowers the data version of schematic files (or "schematic downgrading") by means of **mapping data**, while preserving **block, block entity, entity, and other data** as much as possible,  
converting schematic files **from V7 (MC1.20.5+) to V6 (MC1.20.4-)**, so that **older MC versions** can open **newer MC versions'** schematics with **minimal data loss**.  
  
> [!WARNING]  
> Due to data format differences between different Minecraft/Litematica versions, **it is not guaranteed that all newer-version data can be fully preserved or function properly in older versions**.  
> (To be honest, if something doesn't exist in older versions, pasting it will only get you a [`air`](Why-are-you-trying-to-click-something-that-doesn't-exist?))  
  
> [!TIP]  
> **It is recommended to always keep the original schematic files, and not delete the originals after obtaining conversion results.**  
> If the program fixes bugs or improves conversion logic in the future, keeping the original files allows you to reconvert and get better results.  
> (In short, if you want to use schematics in older versions, don't delete the source schematic you converted from. I mean, schematics are only a few KB. If your hard drive can't even hold that, you might as well delete some po\*n videos. Of course, if you insist on deleting them and **will die** if you don't, I won't stop you either.)  
  
## Project Description
This is an offline conversion tool that does not depend on **any `Minecraft`-related environment**.  
The project is mainly written in `C++` and supports cross-platform builds.  
  
> What? Why not use the **great and safe always-rewriting-everything community brat who jumps around showing off and full of borrow checkers everywhere, with gigantic compile times and huge disk usage, the invincible [`Rust`](https://cubk.cn/rust/)**?  
> I use `C++` because I'm comfortable with it and I like it. What's it to you? If you've got the guts, don't use **[Lies Laundry Machine](https://en.wikipedia.org/wiki/Large_language_model)** to rewrite the whole project, then I'll call you tough.  
  
## Usage
### Input Methods
The converter can convert **one** or **multiple** schematic files **at once**.  
  
**On Windows systems:**  
> [!NOTE]  
> Drag and drop one or more schematic files that need their data version lowered onto the program, then release.  
> *(Of course, you can also use the Unix way on Windows, nya~)*  
> 
> **Special attention!!!** It means dragging **schematic files** onto the **program file**, shown as opening with xxx (program name)!  
> **Absolutely not** starting the program and then dragging **schematic files** into the **program window**! (What the Fu\*k? Who the hell taught you that?)  
> Stop reporting bugs saying the program doesn't work because of this **weird issue**! (Humanity is doomed!)  
  
**On Unix systems:**  
> [!NOTE]  
> Pass one or more schematic files that need their data version lowered as command-line arguments, and execute.
> 
> - Single file
>   ```text
>   ./Litematic_V7_To_V6 <your_schematic>.litematic
>   ```
> - Multiple files
>   ```text
>   ./Litematic_V7_To_V6 <your_schematic_1>.litematic <your_schematic_2>.litematic ...
>   ```
  
### Output Methods
Generated files are saved in the **same directory** as the input files.  
  
Filename format:   
`<original_filename>_V6_[<timestamp(ms)>].<original_extension>`  
  
For example:  
`example.litematic` **->** `example_V6_[1788703616542].litematic`  
  
> [!IMPORTANT]  
> **The program will never overwrite original files under any circumstances, nor will it overwrite any existing conversion results.**  
> The program automatically generates and checks filenames using millisecond-level timestamps.  
> If an extreme conflict occurs (still failing after 10 retries), please check whether the directory contains too many files or try a different path.  
  
## Cross-Platform
This project uses [Github CI](../../actions) to automatically complete cross-platform builds.  
Please download the compiled artifacts for your platform from the [Releases](../../releases) page.  
  
## Implementation and Dependencies
This project's code references parts of [Litematica](https://github.com/sakura-ryoko/litematica)'s code.  
The NBT library used is: [NBT_CPP](https://github.com/chenjunfu2/NBT_CPP)  
Other library dependencies: [zlib](https://github.com/madler/zlib) and [xxhash](https://github.com/Cyan4973/xxHash)  
  
## 1.20.x Mod Version
This project's [JNI version](https://github.com/chenjunfu2/Litematic_V7_To_V6_DynamicLibrary) also serves as the JNI library for [litematica-extra](https://github.com/shuangshun/litematica-extra).  
The project is mainly developed in the current repository; the JNI version syncs more slowly, and may even not be synced at all because I'm **forgetful** (if possible, remember to remind me).  
  
------------------------------------------------------------------------------------------  
  
## Star History
[![Star History Chart](https://api.star-history.com/image?repos=chenjunfu2/Litematic_V7_To_V6&type=date&legend=top-left)](https://www.star-history.com/?repos=chenjunfu2%2FLitematic_V7_To_V6&type=date&legend=top-left)