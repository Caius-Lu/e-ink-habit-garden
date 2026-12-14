using System;
using System.Drawing;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;

internal sealed class InkGardenForm : Form
{
    private readonly Color Paper = Color.FromArgb(244, 239, 224);
    private readonly Color Ink = Color.FromArgb(38, 53, 45);
    private readonly Color Leaf = Color.FromArgb(77, 108, 78);
    private readonly Color Clay = Color.FromArgb(185, 91, 62);
    private readonly TextBox address = new TextBox();
    private readonly Label connection = new Label();
    private readonly Label summary = new Label();
    private readonly FlowLayoutPanel habitList = new FlowLayoutPanel();
    private readonly TextBox quotes = new TextBox();
    private readonly Button saveQuotes = new Button();
    private readonly Button connect;
    private readonly Button refresh;
    private DeviceClient client;
    private bool busy;
    private bool quotesLoaded;
    private string savedQuotes;
    private string draft;
    private string draftAddress;

    private static string ConfigPath
    {
        get
        {
            string dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "InkGarden");
            Directory.CreateDirectory(dir);
            return Path.Combine(dir, "device.txt");
        }
    }

    public InkGardenForm()
    {
        Text = "墨水盆景";
        // Keep the natural two-card layout reachable on compact, scaled displays.
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96, 96);
        AutoScroll = true;
        AutoScrollMinSize = new Size(930, 580);
        ClientSize = new Size(940, 590);
        MinimumSize = new Size(820, 520);
        BackColor = Paper;
        ForeColor = Ink;
        Font = new Font("Microsoft YaHei UI", 10F);
        StartPosition = FormStartPosition.CenterScreen;

        var title = new Label { Text = "墨水盆景", Font = new Font("Microsoft YaHei UI", 26F, FontStyle.Bold), AutoSize = true, Location = new Point(30, 22), ForeColor = Ink };
        var subtitle = new Label { Text = "把认真生活的日子，养成一株看得见的植物。", AutoSize = true, Location = new Point(34, 72), ForeColor = Color.FromArgb(80, 99, 85) };
        Controls.Add(title);
        Controls.Add(subtitle);

        address.Location = new Point(565, 30);
        address.Size = new Size(225, 30);
        address.AccessibleName = "设备地址";
        address.Text = ReadAddress();
        address.TextChanged += (s, e) => ForgetDevice();
        address.KeyDown += (s, e) =>
        {
            if (e.KeyCode == Keys.Enter)
            {
                e.SuppressKeyPress = true;
                connect.PerformClick();
            }
        };
        Controls.Add(address);
        connect = MakeButton("连接", Leaf, new Point(800, 28), new Size(105, 34));
        connect.Click += async (s, e) => await RefreshAllAsync(true);
        Controls.Add(connect);
        connection.Location = new Point(565, 68);
        connection.Size = new Size(350, 40);
        connection.AccessibleName = "设备连接状态";
        connection.ForeColor = Color.FromArgb(80, 99, 85);
        Controls.Add(connection);

        var leftCard = MakeCard(new Point(30, 112), new Size(420, 440));
        var rightCard = MakeCard(new Point(470, 112), new Size(435, 440));
        Controls.Add(leftCard);
        Controls.Add(rightCard);

        var today = new Label { Text = "今日浇水", Font = new Font("Microsoft YaHei UI", 17F, FontStyle.Bold), AutoSize = true, Location = new Point(22, 20), ForeColor = Ink };
        summary.Location = new Point(24, 58);
        summary.Size = new Size(365, 28);
        summary.ForeColor = Clay;
        summary.Font = new Font("Microsoft YaHei UI", 11F, FontStyle.Bold);
        habitList.Location = new Point(20, 96);
        habitList.Size = new Size(380, 270);
        habitList.FlowDirection = FlowDirection.TopDown;
        habitList.WrapContents = false;
        leftCard.Controls.Add(today);
        leftCard.Controls.Add(summary);
        leftCard.Controls.Add(habitList);
        refresh = MakeButton("刷新状态", Ink, new Point(22, 382), new Size(115, 36));
        refresh.Click += async (s, e) => await RefreshAllAsync(false);
        leftCard.Controls.Add(refresh);

        var quoteTitle = new Label { Text = "名言花笺", Font = new Font("Microsoft YaHei UI", 17F, FontStyle.Bold), AutoSize = true, Location = new Point(22, 20), ForeColor = Ink };
        var quoteHint = new Label { Text = "一行一条；保存后墨水屏会自动刷新。", AutoSize = true, Location = new Point(24, 59), ForeColor = Color.FromArgb(80, 99, 85) };
        quotes.Location = new Point(24, 92);
        quotes.Size = new Size(387, 275);
        quotes.AccessibleName = "名言库，一行一条";
        quotes.Multiline = true;
        quotes.ScrollBars = ScrollBars.Vertical;
        quotes.AcceptsReturn = true;
        quotes.BackColor = Color.FromArgb(255, 253, 246);
        quotes.ForeColor = Ink;
        quotes.BorderStyle = BorderStyle.FixedSingle;
        saveQuotes.Text = "保存名言";
        saveQuotes.Location = new Point(24, 382);
        saveQuotes.Size = new Size(115, 36);
        saveQuotes.BackColor = Clay;
        saveQuotes.ForeColor = Color.White;
        saveQuotes.FlatStyle = FlatStyle.Flat;
        saveQuotes.FlatAppearance.BorderSize = 0;
        saveQuotes.Click += async (s, e) => await SaveQuotesAsync();
        rightCard.Controls.Add(quoteTitle);
        rightCard.Controls.Add(quoteHint);
        rightCard.Controls.Add(quotes);
        rightCard.Controls.Add(saveQuotes);

        ForgetDevice();
        Shown += async (s, e) => await RefreshAllAsync(true);
        FormClosing += (s, e) =>
        {
            if (e.CloseReason == CloseReason.UserClosing && (HasEdits() || draft != null))
                e.Cancel = !ConfirmDiscard();
        };
        FormClosed += (s, e) => { if (client != null) client.Dispose(); };
    }

    private Panel MakeCard(Point location, Size size)
    {
        return new Panel { Location = location, Size = size, BackColor = Color.FromArgb(255, 253, 246), BorderStyle = BorderStyle.FixedSingle };
    }

    private Button MakeButton(string text, Color color, Point location, Size size)
    {
        var b = new Button { Text = text, BackColor = color, ForeColor = Color.White, FlatStyle = FlatStyle.Flat, Location = location, Size = size, Cursor = Cursors.Hand };
        b.FlatAppearance.BorderSize = 0;
        return b;
    }

    private static string ReadAddress()
    {
        try
        {
            if (File.Exists(ConfigPath))
            {
                string value = File.ReadAllText(ConfigPath).Trim();
                if (value.Length > 0) return value;
            }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        return "http://einktodo.local";
    }

    private static bool RememberAddress(string value)
    {
        try { File.WriteAllText(ConfigPath, value); return true; }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }

    private bool HasEdits()
    {
        return quotesLoaded && quotes.Text != savedQuotes;
    }

    private bool ConfirmDiscard()
    {
        return MessageBox.Show("名言还没有保存。要放弃这些修改吗？", "未保存的名言",
            MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) == DialogResult.Yes;
    }

    private void SetBusy(bool value)
    {
        busy = value;
        address.Enabled = connect.Enabled = !busy;
        refresh.Enabled = habitList.Enabled = !busy && client != null;
        quotes.ReadOnly = busy || !quotesLoaded;
        saveQuotes.Enabled = !busy && quotesLoaded && client != null;
    }

    private void ClearHabits()
    {
        while (habitList.Controls.Count > 0) habitList.Controls[0].Dispose();
    }

    private void ForgetDevice()
    {
        if (HasEdits() && client != null)
        {
            draft = quotes.Text;
            draftAddress = client.BaseUrl;
        }
        if (client != null) client.Dispose();
        client = null;
        ClearHabits();
        summary.Text = "连接设备后查看今天的日课";
        quotesLoaded = false;
        quotes.Clear();
        connection.Text = "输入墨水屏上的 IP 地址，然后点击连接。";
        SetBusy(false);
    }

    private static void ValidateStatus(DeviceStatus status)
    {
        if (status == null || status.habits == null || status.habits.Length != 3)
            throw new InvalidDataException();
        bool[] seen = new bool[3];
        foreach (HabitInfo habit in status.habits)
        {
            if (habit == null || habit.index < 0 || habit.index >= seen.Length || seen[habit.index])
                throw new InvalidDataException();
            seen[habit.index] = true;
        }
    }

    private async Task RefreshAllAsync(bool loadQuotes)
    {
        if (busy) return;
        DeviceClient pending = null;
        SetBusy(true);
        try
        {
            string target = DeviceClient.NormalizeBaseUrl(address.Text);
            if (draft != null && target != draftAddress && !ConfirmDiscard()) return;
            if (draft != null && target != draftAddress) draft = null;
            connection.Text = "正在连接…";
            if (client == null) pending = new DeviceClient(target);
            DeviceClient dc = client ?? pending;
            DeviceStatus status = await dc.GetStatusAsync();
            if (IsDisposed) return;
            ValidateStatus(status);
            if (pending != null)
            {
                client = pending;
                pending = null;
            }
            connection.Text = "已连接 · " + status.ip;
            if (loadQuotes && !RememberAddress(dc.BaseUrl))
                connection.Text += "（本次未能记住地址）";
            summary.Text = status.done + "/3 已完成 · 成长值 " + status.total + " 滴 · 第 " + status.stage + " 阶段";
            RenderHabits(status);
            if (loadQuotes && !HasEdits())
            {
                try
                {
                    string text = await dc.GetQuotesAsync();
                    if (IsDisposed) return;
                    savedQuotes = text.Replace("\r\n", "\n").Replace("\n", Environment.NewLine);
                    quotes.Text = draft ?? savedQuotes;
                    quotesLoaded = true;
                    if (draft != null) connection.Text += " · 已恢复未保存的名言";
                    draft = null;
                }
                catch (Exception)
                {
                    if (!IsDisposed) connection.Text = "已连接。名言读取失败，请重新点击连接。";
                }
            }
        }
        catch (Exception ex)
        {
            if (IsDisposed) return;
            ForgetDevice();
            connection.Text = ex is ArgumentException ? "地址无效，请输入设备 IP 或完整网址。"
                : ex is InvalidDataException ? "未识别到墨水盆景，请检查设备地址。"
                : "连接失败。请确认在同一 Wi-Fi，改填屏幕 IP 后重试。";
        }
        finally
        {
            if (pending != null) pending.Dispose();
            if (!IsDisposed) SetBusy(false);
        }
    }

    private async Task CheckInAsync(int index)
    {
        if (busy || client == null) return;
        SetBusy(true);
        try
        {
            connection.Text = "正在浇水…";
            await client.CheckInAsync(index);
        }
        catch (Exception ex)
        {
            if (!IsDisposed) connection.Text = ex is InvalidOperationException
                ? ex.Message : "打卡结果未知。请先刷新状态，不要重复浇水。";
            return;
        }
        finally { if (!IsDisposed) SetBusy(false); }
        // A legacy 409 is ambiguous. Read status once; never repeat the write.
        if (IsDisposed) return;
        await RefreshAllAsync(false);
    }

    private void RenderHabits(DeviceStatus status)
    {
        ClearHabits();
        foreach (HabitInfo habit in status.habits)
        {
            var row = new Panel { Width = 370, Height = 78, Margin = new Padding(0, 0, 0, 8), BackColor = Color.FromArgb(248, 245, 235) };
            var name = new Label { Text = (habit.done ? "●  " : "○  ") + habit.name, Location = new Point(14, 13), Size = new Size(210, 25), Font = new Font("Microsoft YaHei UI", 12F, FontStyle.Bold), ForeColor = habit.done ? Leaf : Ink };
            var streak = new Label { Text = "连续 " + habit.streak + " 天 · 累计 " + habit.total + " 次", Location = new Point(16, 45), Size = new Size(240, 22), ForeColor = Color.FromArgb(80, 99, 85) };
            row.Controls.Add(name);
            row.Controls.Add(streak);
            if (!habit.done)
            {
                int index = habit.index;
                var check = MakeButton("浇水", Leaf, new Point(278, 20), new Size(76, 36));
                check.AccessibleName = "浇水：" + habit.name;
                check.Click += async (s, e) => await CheckInAsync(index);
                row.Controls.Add(check);
            }
            else
            {
                row.Controls.Add(new Label { Text = "今日完成", Location = new Point(287, 30), AutoSize = true, ForeColor = Leaf });
            }
            habitList.Controls.Add(row);
        }
    }

    private async Task SaveQuotesAsync()
    {
        if (busy || client == null || !quotesLoaded) return;
        SetBusy(true);
        try
        {
            connection.Text = "正在保存名言…";
            await client.SaveQuotesAsync(quotes.Text.Replace("\r\n", "\n"));
            if (IsDisposed) return;
            savedQuotes = quotes.Text;
            connection.Text = "名言已保存，墨水屏正在刷新。";
        }
        catch (Exception)
        {
            if (!IsDisposed) connection.Text = "保存未确认。内容已保留，请检查连接后再试。";
        }
        finally { if (!IsDisposed) SetBusy(false); }
    }
}

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new InkGardenForm());
    }
}
