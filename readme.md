下载 [最新版 Windows x64](https://github.com/M-ls/activate-windows-manager/releases/latest/download/activate-windows-manager.exe)。更新前请先从系统托盘退出旧版。

源项目：https://github.com/MrGlockenspiel/activate-linux/
文档：https://github.com/MrGlockenspiel/activate-linux/blob/main/ARGS.md
原始资源版本：https://github.com/MrGlockenspiel/activate-linux/actions/runs/11977535666
任务栏一直常驻个console的强迫症…………
~~同目录Resources文件夹和里面的activate-windows-mingw64.exe不能动~~
扔到temp文件夹了

## Windows 叠加层

输入示例 `-t "中文 标题" -m "内容 A&B" -f "微软雅黑"`。宽高用 `-x` 和 `-y`，颜色和透明度用 `-c 0.77-0.77-0.77-0.4`。

常规编译直接使用仓库中的 `Resources/activate_windows.exe`。若修改了内嵌程序，在项目根目录用 Docker Desktop 的 Linux 容器模式执行以下命令，然后重新编译 Release。

```powershell
docker build --output type=local,dest=Resources .\Resources\backend
```

构建基于 [activate-linux 4fb981d](https://github.com/MrGlockenspiel/activate-linux/tree/4fb981d69a48bd79d08812a072dad759ab8311f5)（[GPLv3](https://github.com/MrGlockenspiel/activate-linux/blob/4fb981d69a48bd79d08812a072dad759ab8311f5/LICENSE.md)）。`windows.patch` 处理 Unicode 参数和预设切换，`overlay.c` 和 `draw.c` 替换上游 Windows 窗口与绘制逻辑。
