using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using System.Windows.Forms;

[assembly: AssemblyTitle("Silent Hill 2 Exploration Setup")]
[assembly: AssemblyCompany("Lullaby Games Studio")]
[assembly: AssemblyProduct("Silent Hill 2 Exploration")]
[assembly: AssemblyVersion("2.2.1.0")]

internal sealed class SetupForm : Form
{
    readonly ComboBox language = new ComboBox();
    readonly Label folderLabel = new Label();
    readonly TextBox folder = new TextBox();
    readonly Button browse = new Button();
    readonly Button install = new Button();
    readonly Label status = new Label();
    bool busy;
    bool French { get { return language.SelectedIndex == 0; } }
    string T(string fr, string en) { return French ? fr : en; }

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new SetupForm());
    }

    public SetupForm()
    {
        Text = "Silent Hill 2 Exploration · v2.2.1";
        Font = new Font("Segoe UI", 10);
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96, 96);
        ClientSize = new Size(600, 272);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        var title = new Label { Text = "Silent Hill 2 Exploration", AutoSize = true,
            Location = new Point(20, 20), Font = new Font(Font, FontStyle.Bold) };
        language.SetBounds(448, 16, 130, 32);
        language.DropDownStyle = ComboBoxStyle.DropDownList;
        language.AccessibleName = "Langue / Language";
        language.Items.AddRange(new object[] { "Français", "English" });
        folderLabel.SetBounds(20, 72, 558, 27);
        folder.SetBounds(20, 101, 424, 30);
        browse.SetBounds(454, 98, 124, 32);
        status.SetBounds(20, 146, 558, 63);
        install.SetBounds(418, 216, 160, 36);
        Controls.AddRange(new Control[] { title, language, folderLabel, folder, browse, status, install });
        AcceptButton = install;

        string here = AppDomain.CurrentDomain.BaseDirectory;
        if (File.Exists(Path.Combine(here, "sh2pc.exe"))) folder.Text = here;
        language.SelectedIndexChanged += delegate { SetLabels(); };
        language.SelectedIndex = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "fr" ? 0 : 1;
        folder.TextChanged += delegate { SetLabels(); };
        browse.Click += delegate {
            using (var dialog = new FolderBrowserDialog()) {
                dialog.Description = folderLabel.Text;
                dialog.ShowNewFolderButton = false;
                if (Directory.Exists(folder.Text)) dialog.SelectedPath = folder.Text;
                if (dialog.ShowDialog(this) == DialogResult.OK) folder.Text = dialog.SelectedPath;
            }
        };
        install.Click += delegate { StartInstall(); };
        FormClosing += delegate(object sender, FormClosingEventArgs e) {
            if (busy && e.CloseReason == CloseReason.UserClosing) e.Cancel = true;
        };
    }

    void SetLabels()
    {
        folderLabel.Text = T("Dossier du jeu contenant sh2pc.exe", "Game folder containing sh2pc.exe");
        folder.AccessibleName = folderLabel.Text;
        browse.Text = T("Parcourir…", "Browse…");
        install.Text = T("Installer le mod", "Install mod");
        install.Enabled = !String.IsNullOrWhiteSpace(folder.Text) && !busy;
        status.Text = T("Ferme le jeu avant de lancer l’installation.", "Close the game before installing.");
    }

    void StartInstall()
    {
        if (busy) return;
        string target = folder.Text.Trim();
        bool french = French;
        if (!Directory.Exists(target) || !File.Exists(Path.Combine(target, "sh2pc.exe"))) {
            status.Text = T("Dossier incorrect. Choisis celui qui contient sh2pc.exe.",
                            "Choose the game folder containing sh2pc.exe.");
            return;
        }
        busy = true;
        folder.Enabled = browse.Enabled = language.Enabled = install.Enabled = false;
        status.Text = T("Installation en cours…", "Installing…");
        var worker = new BackgroundWorker();
        worker.DoWork += delegate { InstallFiles(target, french); };
        worker.RunWorkerCompleted += delegate(object sender, RunWorkerCompletedEventArgs e) {
            busy = false;
            folder.Enabled = browse.Enabled = language.Enabled = install.Enabled = true;
            status.Text = e.Error == null
                ? T("Installation terminée. En jeu, Ctrl+Maj+M ouvre le menu et Ctrl+Maj+C active la caméra libre.",
                    "Installed. In game, Ctrl+Shift+M opens the menu and Ctrl+Shift+C toggles the free camera.")
                : e.Error.Message;
            worker.Dispose();
        };
        worker.RunWorkerAsync();
    }

    static void InstallFiles(string target, bool french)
    {
        string temp = Path.Combine(Path.GetTempPath(), "SH2-Exploration-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(temp);
        try {
            foreach (string name in new[] { "Exploration.asi", "Installer.ps1" }) {
                using (var input = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
                using (var output = new FileStream(Path.Combine(temp, name), FileMode.CreateNew, FileAccess.Write))
                    input.CopyTo(output);
            }
            // Only fixed switches reach PowerShell. Pass the selected folder as data.
            var start = new ProcessStartInfo {
                FileName = Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe"),
                WorkingDirectory = temp, UseShellExecute = false, CreateNoWindow = true,
                RedirectStandardError = true, StandardErrorEncoding = Encoding.UTF8,
                Arguments = "-NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File .\\Installer.ps1 -Language " +
                            (french ? "fr" : "en")
            };
            start.EnvironmentVariables["SH2_EXPLORATION_TARGET"] = Path.GetFullPath(target);
            using (var process = Process.Start(start)) {
                string error = process.StandardError.ReadToEnd().Trim();
                process.WaitForExit();
                if (process.ExitCode != 0) throw new IOException(error.Length > 0 ? error :
                    (french ? "Échec de l’installation." : "Installation failed."));
            }
        } finally {
            // The folder contains only the two files created by this invocation.
            File.Delete(Path.Combine(temp, "Exploration.asi"));
            File.Delete(Path.Combine(temp, "Installer.ps1"));
            Directory.Delete(temp);
        }
    }
}
