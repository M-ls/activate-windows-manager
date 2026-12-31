using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace activate_windows_manager
{
    public partial class Form1 : Form
    {
        public Form1()
        {
            InitializeComponent();
            miscell();
            this.Resize += MyForm_Resize;
        }

        readonly string tips = "参数：\n-p: 预设参数（\"mac\"、\"bsd\"、\"linux\"、\"hurd\"、\"windows\"、\"unix\"、\"deck\"、\"reactos\"、\"m$\"）\n-t: 自定义标题行\n-m: 自定义内容行\n-b: 加粗\n-i: 斜体\n-f: 自定义字体\n-c: 自定义颜色\n-x: 自定义叠加层宽度\n-y: 自定义叠加层高度\n-s: 自定义缩放\n";
        const string resourcePath = "activate_windows_manager.Resources.activate_windows.exe";
        string tempExePath;
        Process overlay;

        private async void startClick_Click(object sender, EventArgs e)
        {
            await RunOverlayAsync(customArguments.Text, true);
        }
        private async void stopClick_Click(object sender, EventArgs e)
        {
            await RunOverlayAsync("-K", false);
        }
        private void helpButton_Click(object sender, EventArgs e)
        {
            toolTip.Show(tips, helpButton, 5000);
        }
        private void consoleButton_Click(object sender, EventArgs e)
        {
            new consoleForm().Show();
        }
        private void NotifyIcon_DoubleClick(object sender, EventArgs e)
        {
            ShowWindow(sender, e);
        }
        private void Form1_FormClosing(object sender, FormClosingEventArgs e)
        {
            try
            {
                if (overlay != null && !overlay.HasExited)
                {
                    using (var stop = Process.Start(OverlayStartInfo(tempExePath, "-K")))
                        stop.WaitForExit(1000);
                    overlay.WaitForExit(1000);
                }
                if (tempExePath != null)
                    File.Delete(tempExePath);
            }
            catch (Exception ex)
            {
                MessageBox.Show(ex.Message, "关闭叠加层失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
        private void ShowWindow(object sender, EventArgs e)
        {
            this.Show();
            this.WindowState = FormWindowState.Normal;
            this.ShowInTaskbar = true;
        }
        private void MyForm_Resize(object sender, EventArgs e)
        {
            if (this.WindowState == FormWindowState.Minimized)
            {
                this.ShowInTaskbar = false;
                this.Hide();
            }
        }
        public void miscell()
        {
            ToolTip tooltip = new ToolTip()
            {
                OwnerDraw = true // 启用自定义绘制
            };
            toolTip.SetToolTip(customArguments, tips);
            toolTip.SetToolTip(helpButton, tips);
            toolTip.Draw += ToolTip_Draw;

            // 初始化 NotifyIcon
            NotifyIcon notifyIcon = new NotifyIcon
            {
                Icon = this.Icon, // 设置托盘图标（可以替换为自定义图标）
                Text = "activate-windows", // 鼠标悬停时显示的提示文本
                Visible = true
            };
            // 创建右键菜单
            ContextMenuStrip contextMenu = new ContextMenuStrip();
            contextMenu.Items.Add("显示窗口", null, ShowWindow);
            contextMenu.Items.Add("退出", null, (sender, e) => Close());
            notifyIcon.ContextMenuStrip = contextMenu;

            // 添加双击事件
            notifyIcon.DoubleClick += NotifyIcon_DoubleClick;
        }
        private void ToolTip_Draw(object sender, DrawToolTipEventArgs e)
        {
            using (Font font = new Font("Consolas", 9, FontStyle.Bold)) // 自定义字体
            {
                // 设置背景颜色
                e.Graphics.FillRectangle(Brushes.Azure, e.Bounds);

                // 绘制文本
                e.Graphics.DrawString(e.ToolTipText, font, Brushes.Black, e.Bounds);
            }
        }
        static string ExtractOverlay()
        {
            // 每个管理器只启动本次释放的版本，避免复用被旧进程占用的临时文件。
            string path = Path.Combine(Path.GetTempPath(), $"activate_windows_{Guid.NewGuid():N}.exe");
            using (Stream resource = Assembly.GetExecutingAssembly().GetManifestResourceStream(resourcePath))
            {
                if (resource == null)
                    throw new FileNotFoundException(resourcePath);
                using (var file = new FileStream(path, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                    resource.CopyTo(file);
            }
            return path;
        }

        static ProcessStartInfo OverlayStartInfo(string path, string arguments)
        {
            return new ProcessStartInfo
            {
                FileName = path,
                // Windows 直接传递 Unicode 命令行。内嵌程序在 wmain 中转换成 UTF-8。
                Arguments = arguments,
                UseShellExecute = false,
                CreateNoWindow = true,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                StandardOutputEncoding = Encoding.UTF8,
                StandardErrorEncoding = Encoding.UTF8
            };
        }

        async Task RunOverlayAsync(string arguments, bool start)
        {
            if (start && overlay != null && !overlay.HasExited)
                return;
            try
            {
                if (tempExePath == null)
                    tempExePath = ExtractOverlay();
                using (var process = Process.Start(OverlayStartInfo(tempExePath, arguments)))
                {
                    if (start)
                        overlay = process;
                    try
                    {
                        var output = process.StandardOutput.ReadToEndAsync();
                        var error = process.StandardError.ReadToEndAsync();
                        await Task.WhenAll(output, error, Task.Run(() => process.WaitForExit()));
                        Console.WriteLine(output.Result);
                        Console.WriteLine(error.Result);
                    }
                    finally
                    {
                        if (overlay == process)
                            overlay = null;
                    }
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show(ex.Message, "叠加层错误", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }
}
