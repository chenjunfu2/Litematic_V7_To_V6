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
This is an offline conversion tool that does not depend on **any `Minecraft-related` environment**.  
The project is mainly written in `C++` and supports cross-platform builds.  
  
> What? Why not use the **great and safe always-rewriting-everything community brat who jumps around showing off and full of borrow checkers everywhere, with gigantic compile times and huge disk usage, the invincible [`Rust`](https://cubk.cn/rust/)**?  
> I use `C++` because I'm comfortable with it and I like it. What's it to you? If you've got the guts, don't use **[Lies Laundry Machine](https://en.wikipedia.org/wiki/Large_language_model)** to rewrite the whole project, then I'll call you tough.  
  
### About AI
Over `95%` of the project's **code** is written **by hand**, while the remaining `5%` or less is produced by **asking AI at human request** and then **reviewed and revised by humans**. The project **does not permit** any automated Agent to **directly modify** it. Non-code content such as comments, analysis, and reviews **is not counted toward** the AI percentage.  
  
> (Old-school handcrafting — you deserve it!)  
> (Automated Agents are what the masses love; your hardcore handcrafting has no skill at all.)  
> (It is important to clarify that the use of AI does not necessarily mean that the entire process or all of the content was generated by AI. Nor does it imply that there was no human involvement, modification, or independently completed work. The mere fact that AI was involved is insufficient to determine the extent of its contribution to the overall workflow, let alone equate partial use of AI with complete reliance on it.)  
   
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
> **The program does not modify or overwrite the original file**: the output name always carries a dedicated suffix, so it cannot, in principle, collide with the input name.  
> Before writing, the program checks for an unused filename; under normal use it will not overwrite existing conversion results.  
> Note: this check is not atomic, so existing results could still be overwritten in theory (for example, when multiple processes convert the same file and hit a race condition).  
> If 10 consecutive candidate filenames are already taken, the program reports an error and gives up on that file; simply retry later.  
  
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
