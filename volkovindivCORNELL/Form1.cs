using System;
using System.Drawing;
using System.Numerics;
using System.Windows.Forms;

namespace CornellRoom
{
    public partial class Form1 : Form
    {
        public Form1()
        {
            InitializeComponent();
            ballBox.SelectedIndex = 0;
            cubeBox.SelectedIndex = 0;
            wallBox.SelectedIndex = 0;
            xBox.Enabled = yBox.Enabled = zBox.Enabled = false;
        }

        private void ChangeLight(object sender, EventArgs e)
        {
            xBox.Enabled = yBox.Enabled = zBox.Enabled = secondLight.Checked;
        }

        private void DrawRoom(object sender, EventArgs e)
        {
            Material ball = (Material)ballBox.SelectedIndex;
            Material cube = (Material)cubeBox.SelectedIndex;
            Scene scene = new Scene(ball, cube, wallBox.SelectedIndex);

            if (secondLight.Checked)
            {
                float x = (float)xBox.Value;
                float y = (float)yBox.Value;
                float z = (float)zBox.Value;
                scene.Lights.Add(new Vector3(x, y, z));
            }

            Image old = picture.Image;
            picture.Image = scene.Draw(1080, 870);
            old?.Dispose();
        }
    }
}
