using System;
using System.IO.Ports;

class Program
{
    static void Main()
    {
        SerialPort seriPort = new SerialPort();

        seriPort.PortName = "COM8";
        seriPort.BaudRate = 115200;
        seriPort.DataBits = 8;
        seriPort.Parity = Parity.None;
        seriPort.StopBits = StopBits.One;

        try
        {
            seriPort.Open();

            Console.WriteLine("UART baglantisi kuruldu.");
            Console.WriteLine("Potansiyometre degeri:");
            Console.WriteLine();

            byte[] veri = new byte[4];

            while (true)
            {
                // MCU'dan 4 byte oku
                int okunan = 0;

                while (okunan < 4)
                {
                    okunan += seriPort.Read(
                        veri,
                        okunan,
                        4 - okunan
                    );
                }

                // 4 byte'i tekrar 32 bit sayiya birlestir
                uint adc =
                    ((uint)veri[0] << 24) |
                    ((uint)veri[1] << 16) |
                    ((uint)veri[2] << 8) |
                    veri[3];

                // MCU tarafindan gonderilen \r karakterini oku
                seriPort.ReadChar();

                double gerilim = adc * 3.3 / 4095.0;

                Console.Write(
                    "\rADC: {0,4}   Gerilim: {1:F2} V   ",
                    adc,
                    gerilim
                );
            }
        }
        catch (Exception hata)
        {
            Console.WriteLine("Hata: " + hata.Message);
        }
        finally
        {
            if (seriPort.IsOpen)
            {
                seriPort.Close();
            }
        }
    }
}