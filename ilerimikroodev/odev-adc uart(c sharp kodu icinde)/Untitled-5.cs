// SharpDevelop (Windows Application) - Tiva LaunchPad'e UART ile mesaj ve saat gonderir
// Gonderilen satirlar:  M<mesaj>\n   ve   T<ss:dd:sn>\n     (9600 8N1)

using System;
using System.Drawing;
using System.Globalization;
using System.IO.Ports;
using System.Windows.Forms;

namespace UartSaatLcd
{
    public class AnaForm : Form
    {
        private readonly SerialPort port = new SerialPort();
        private readonly Timer zamanlayici = new Timer();
        private readonly ComboBox cmbPort = new ComboBox();
        private readonly Button btnYenile = new Button();
        private readonly Button btnBaglan = new Button();
        private readonly TextBox txtMesaj = new TextBox();
        private readonly Button btnGonder = new Button();
        private readonly Label lblSaat = new Label();
        private readonly Label lblDurum = new Label();
        private string sonSaat = "";

        public AnaForm()
        {
            Text = "UART ile LCD'ye Veri ve Saat";
            ClientSize = new Size(360, 190);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;

            cmbPort.SetBounds(15, 16, 110, 24);
            cmbPort.DropDownStyle = ComboBoxStyle.DropDownList;
            btnYenile.SetBounds(135, 15, 90, 26);
            btnYenile.Text = "Yenile";
            btnBaglan.SetBounds(235, 15, 110, 26);
            btnBaglan.Text = "Bağlan";

            txtMesaj.SetBounds(15, 61, 210, 24);
            txtMesaj.MaxLength = 16;            // LCD satiri 16 karakter
            btnGonder.SetBounds(235, 60, 110, 26);
            btnGonder.Text = "Mesajı Gönder";
            btnGonder.Enabled = false;

            lblSaat.SetBounds(15, 100, 330, 40);
            lblSaat.Font = new Font("Consolas", 20);
            lblDurum.SetBounds(15, 155, 330, 22);
            lblDurum.Text = "Bağlı değil";

            Controls.AddRange(new Control[] {
                cmbPort, btnYenile, btnBaglan, txtMesaj, btnGonder, lblSaat, lblDurum });
            AcceptButton = btnGonder;           // Enter tusu mesaji gonderir

            port.BaudRate = 9600;
            port.DataBits = 8;
            port.Parity = Parity.None;
            port.StopBits = StopBits.One;
            port.WriteTimeout = 500;

            btnYenile.Click += delegate { PortlariListele(); };
            btnBaglan.Click += delegate { BaglanVeyaKes(); };
            btnGonder.Click += delegate { Gonder("M" + AsciiYap(txtMesaj.Text)); };
            FormClosing += delegate { zamanlayici.Stop(); Kapat(); };

            PortlariListele();
            zamanlayici.Interval = 100;         // saniye degisimini kacirmamak icin
            zamanlayici.Tick += delegate { SaatiGuncelle(); };
            zamanlayici.Start();
        }

        private void PortlariListele()
        {
            cmbPort.Items.Clear();
            foreach (string ad in SerialPort.GetPortNames())
                cmbPort.Items.Add(ad);
            if (cmbPort.Items.Count > 0)
                cmbPort.SelectedIndex = 0;
        }

        private void BaglanVeyaKes()
        {
            if (port.IsOpen)
            {
                Kapat();
                DurumYaz("Bağlantı kesildi");
                return;
            }
            if (cmbPort.SelectedItem == null)
            {
                DurumYaz("Önce bir COM port seç");
                return;
            }
            try
            {
                port.PortName = cmbPort.SelectedItem.ToString();
                port.Open();
                sonSaat = "";                   // saat hemen gonderilsin
                DurumYaz(port.PortName + " bağlandı");
            }
            catch (Exception hata)
            {
                DurumYaz("Hata: " + hata.Message);
            }
        }

        private void SaatiGuncelle()
        {
            string saat = DateTime.Now.ToString("HH:mm:ss", CultureInfo.InvariantCulture);
            if (saat == sonSaat)
                return;
            sonSaat = saat;
            lblSaat.Text = saat;
            if (port.IsOpen)
                Gonder("T" + saat);
        }

        private void Gonder(string satir)
        {
            try
            {
                port.Write(satir + "\n");
            }
            catch (Exception hata)
            {
                Kapat();
                DurumYaz("Hata: " + hata.Message);
            }
        }

        private void Kapat()
        {
            try { port.Close(); }
            catch (Exception) { }
        }

        private void DurumYaz(string yazi)
        {
            lblDurum.Text = yazi;
            btnBaglan.Text = port.IsOpen ? "Bağlantıyı Kes" : "Bağlan";
            btnGonder.Enabled = port.IsOpen;
            cmbPort.Enabled = !port.IsOpen;
        }

        // LCD Turkce karakterleri gosteremez; benzer harfe cevrilir
        public static string AsciiYap(string s)
        {
            const string tr = "çÇğĞıİöÖşŞüÜ";
            const string en = "cCgGiIoOsSuU";
            char[] sonuc = s.ToCharArray();
            for (int i = 0; i < sonuc.Length; i++)
            {
                int yer = tr.IndexOf(sonuc[i]);
                if (yer >= 0)
                    sonuc[i] = en[yer];
                else if (sonuc[i] < ' ' || sonuc[i] > '~')
                    sonuc[i] = '?';
            }
            return new string(sonuc);
        }
    }

    internal static class Program
    {
        [STAThread]
        private static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new AnaForm());
        }
    }
}