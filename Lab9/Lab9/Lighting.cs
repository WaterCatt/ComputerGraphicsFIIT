using System;
using System.Drawing;

namespace Lab9
{
    public static class Lighting
    {
        public static Color Lambert(Point3D normal, Point3D worldPos, Point3D lightPos, Color objectColor)
        {
            if (normal.Length() <= 1e-9) //нормаль +-нулевая - черный возвращаем
                return Color.Black;

            Point3D n = normal.Copy(); //беру копию нормали и нормализую её, копия тк программа может юзать нормаль в других местах
            n.Normalize();

            Point3D toLight = lightPos - worldPos; //вектор от точки поверхности к источнику света, если близко -черный, иначе нормальзуем
            if (toLight.Length() <= 1e-9)
                return Color.Black;
            toLight.Normalize();

            double diffuse = Math.Max(0.0, Point3D.Dot(n, toLight)); //скалярное произведение (свет падает на поверхность +- 1, под острым углом - 0-1, поверхность отвернута от света <0, приводим к 0)
            const double ambient = 0.15;//минимальная подсветка
            double intensity = ambient + (1.0 - ambient) * diffuse;

            int r = Clamp(objectColor.R * intensity);
            int g = Clamp(objectColor.G * intensity);
            int b = Clamp(objectColor.B * intensity);
            return Color.FromArgb(r, g, b);
        }

        

        private static int Clamp(double v)
        {
            if (v < 0) 
                return 0;
            if (v > 255) 
                return 255;
            return (int)v;
        }

        public static int PackColor(Color c)
        {
            return (c.A << 24) | (c.R << 16) | (c.G << 8) | c.B;
        }
    }
}