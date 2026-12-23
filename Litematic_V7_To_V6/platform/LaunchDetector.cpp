#ifdef _WIN32
#include <windows.h>
#include <stdlib.h>

//检测是否可能是由文件资源管理器启动，是返回true（被start的程序可能误判），
//利用控制台是否唯一来确定，控制台启动终端复用则不为1
bool OwnsConsoleAlone(void)
{
    DWORD pids[4];
    return GetConsoleProcessList(pids, 4) == 1;
}

void Pause(void)
{
    system("pause");
}

#endif // _WIN32
