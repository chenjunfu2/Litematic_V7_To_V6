#pragma once

#ifdef _WIN32
bool OwnsConsoleAlone(void);//可能由文件资源管理器启动则返回true
void Pause(void);
#endif // _WIN32
