using System;
using System.Collections.Generic;
using System.Drawing;
using System.Numerics;

namespace CornellRoom
{
    enum Material { Matte, Mirror, Transparent }
    enum Shape { Ball, Cube }

    class Figure
    {
        public Shape Type;
        public Material Mat;
        public Vector3 Center;
        public Vector3 Color;
        public float Size;

        public Figure(Shape type, Vector3 center, float size, Vector3 color, Material mat = Material.Matte)
        {
            Type = type;
            Center = center;
            Size = size;
            Color = color;
            Mat = mat;
        }
    }

    class Scene
    {
        private const float eps = 0.0001f;
        private Vector3[] normals = {
            new Vector3(-1, 0, 0),
            new Vector3(1, 0, 0),
            new Vector3(0, -1, 0),
            new Vector3(0, 1, 0),
            new Vector3(0, 0, -1),
            new Vector3(0, 0, 1)
        };
        private List<Figure> objects = new List<Figure>();
        public List<Vector3> Lights = new List<Vector3>();
        private Vector3 mirrorWall;

        public Scene(Material ball, Material cube, int wall)
        {
            if (wall == 1) mirrorWall = normals[0];
            if (wall == 2) mirrorWall = normals[1];
            if (wall == 3) mirrorWall = normals[5];
            if (wall == 4) mirrorWall = normals[2];

            Lights.Add(new Vector3(0, 3, 0));

            objects.Add(new Figure(Shape.Ball, new Vector3(2.3f, -3f, 0f), 1f, new Vector3(1f, 1f, 1f), ball));
            objects.Add(new Figure(Shape.Cube, new Vector3(-2.3f, -3f, 0f), 1f, new Vector3(0, 0, 1), cube));
            objects.Add(new Figure(Shape.Cube, new Vector3(2f, -2f, 3f), 2f, new Vector3(1f, 0f, 0f)));
            objects.Add(new Figure(Shape.Ball, new Vector3(-2f, -3.3f, 3f), 0.7f, new Vector3(0.3f, 0.9f, 0.2f)));
        }

        public Bitmap Draw(int width, int height)
        {
            Bitmap image = new Bitmap(width, height);
            Vector3 eye = new Vector3(0, 0, -3.9f);
            Vector3 front = Vector3.Normalize(new Vector3(0, -0.5f, 1));
            Vector3 right = new Vector3(1, 0, 0);
            Vector3 up = Vector3.Cross(front, right);

            for (int y = 0; y < height; y++)
            {
                for (int x = 0; x < width; x++)
                {
                    float dx = x + 0.5f - width / 2f;
                    float dy = height / 2f - y - 0.5f;

                    Vector3 dir = Vector3.Normalize(dx * right + dy * up + height * 0.5f * front);
                    Vector3 color = Trace(eye, dir, 6);
                    color = Vector3.Clamp(color, Vector3.Zero, Vector3.One);
                    int r = (int)(255 * MathF.Sqrt(color.X));
                    int g = (int)(255 * MathF.Sqrt(color.Y));
                    int b = (int)(255 * MathF.Sqrt(color.Z));
                    image.SetPixel(x, y, Color.FromArgb(r, g, b));
                }
            }
            return image;
        }

        private float Hit(Figure f, Vector3 start, Vector3 dir, out Vector3 normal)
        {
            Vector3 p = start - f.Center;
            if (f.Type == Shape.Ball)
                return HitBall(p, dir, f.Size, out normal);

            return HitCube(p, dir, f.Size, out normal);
        }

        private float HitBall(Vector3 p, Vector3 dir, float radius, out Vector3 normal)
        {
            float b = Vector3.Dot(p, dir);
            float c = Vector3.Dot(p, p) - radius * radius;
            float d = b * b - c;
            normal = Vector3.Zero;
            if (d < 0) return float.PositiveInfinity;

            float root = MathF.Sqrt(d);
            float t = -b - root;
            if (t <= eps) t = -b + root;
            if (t <= eps) return float.PositiveInfinity;

            normal = Vector3.Normalize(p + t * dir);
            return t;
        }

        private float HitCube(Vector3 p, Vector3 dir, float size, out Vector3 normal)
        {
            float best = float.PositiveInfinity;
            normal = Vector3.Zero;

            foreach (Vector3 n in normals)
            {
                float d = Vector3.Dot(dir, n);
                if (d == 0) continue;

                float t = (size - Vector3.Dot(p, n)) / d;
                if (t <= 0 || t >= best) continue;

                Vector3 point = p + t * dir;
                if (Math.Abs(point.X) <= size + eps && Math.Abs(point.Y) <= size + eps && Math.Abs(point.Z) <= size + eps)
                {
                    best = t;
                    normal = n;
                }
            }
            return best;
        }

        private float GetLight(Vector3 p, Vector3 n)
        {
            float sum = 0.08f;
            foreach (Vector3 light in Lights)
            {
                Vector3 v = light - p;
                float dist = v.Length();
                if (dist < eps) continue;

                Vector3 dir = v / dist;
                float k = Vector3.Dot(n, dir);
                if (k <= 0) continue;

                foreach (Figure f in objects)
                {
                    float t = Hit(f, p + n * eps, dir, out _);
                    if (t >= dist - eps) continue;

                    if (f.Mat != Material.Transparent)
                    {
                        k = 0;
                        break;
                    }
                    k *= 0.7f;
                }
                sum += k * 1.5f / (1 + 0.025f * dist * dist);
            }
            return sum;
        }

        private Vector3 Trace(Vector3 start, Vector3 dir, int depth)
        {
            float best = HitCube(start, dir, 4, out Vector3 n);
            Material mat = n == mirrorWall ? Material.Mirror : Material.Matte;
            Vector3 color = new Vector3(0.8f);

            if (n == new Vector3(-1, 0, 0)) color = new Vector3(0.8f, 0.05f, 0.05f);
            if (n == new Vector3(1, 0, 0)) color = new Vector3(0.05f, 0.6f, 0.1f);

            foreach (Figure f in objects)
            {
                float t = Hit(f, start, dir, out Vector3 normal);
                if (t >= best - eps) continue;

                best = t;
                n = normal;
                color = f.Color;
                mat = f.Mat;
            }

            if (float.IsPositiveInfinity(best)) return Vector3.Zero;

            Vector3 p = start + best * dir;

            bool inside = Vector3.Dot(dir, n) > 0;

            if (inside) n = -n;

            if (mat == Material.Matte || depth == 0) return color * GetLight(p, n);

            Vector3 reflec = Trace(p + eps * n, Vector3.Reflect(dir, n), depth - 1);

            if (mat == Material.Mirror) return reflec;

            float k = inside ? 1.2f / 1f : 1f / 1.2f;
            float cos = -Vector3.Dot(dir, n);

            float d = 1 - k * k * (1 - cos * cos);
            if (d < 0) return reflec;

            Vector3 newDir = k * dir + (k * cos - MathF.Sqrt(d)) * n;
            Vector3 refrac = Trace(p - eps * n, Vector3.Normalize(newDir), depth - 1);
            return 0.1f * reflec + 0.9f * refrac;
        }
    }
}
