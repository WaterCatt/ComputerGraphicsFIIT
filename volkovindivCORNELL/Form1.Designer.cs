using System.Drawing;
using System.Windows.Forms;

namespace CornellRoom
{
    partial class Form1
    {
        private PictureBox picture;
        private Label ballLabel;
        private ComboBox ballBox;
        private Label cubeLabel;
        private ComboBox cubeBox;
        private Label wallLabel;
        private ComboBox wallBox;
        private CheckBox secondLight;
        private Label xLabel;
        private NumericUpDown xBox;
        private Label yLabel;
        private NumericUpDown yBox;
        private Label zLabel;
        private NumericUpDown zBox;
        private Button drawButton;

        private void InitializeComponent()
        {
            picture = new PictureBox();
            ballLabel = new Label();
            ballBox = new ComboBox();
            cubeLabel = new Label();
            cubeBox = new ComboBox();
            wallLabel = new Label();
            wallBox = new ComboBox();
            secondLight = new CheckBox();
            xLabel = new Label();
            xBox = new NumericUpDown();
            yLabel = new Label();
            yBox = new NumericUpDown();
            zLabel = new Label();
            zBox = new NumericUpDown();
            drawButton = new Button();
            SuspendLayout();

            picture.Name = "picture";
            picture.Location = new Point(12, 12);
            picture.Size = new Size(720, 580);
            picture.Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right;
            picture.SizeMode = PictureBoxSizeMode.Zoom;

            ballLabel.Name = "ballLabel";
            ballLabel.Location = new Point(752, 20);
            ballLabel.Size = new Size(176, 20);
            ballLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            ballLabel.Text = "Передний шар";

            ballBox.Name = "ballBox";
            ballBox.Location = new Point(752, 42);
            ballBox.Size = new Size(176, 23);
            ballBox.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            ballBox.DropDownStyle = ComboBoxStyle.DropDownList;
            ballBox.Items.AddRange(new object[] { "Матовый", "Зеркальный", "Прозрачный" });

            cubeLabel.Name = "cubeLabel";
            cubeLabel.Location = new Point(752, 81);
            cubeLabel.Size = new Size(176, 20);
            cubeLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            cubeLabel.Text = "Передний куб";

            cubeBox.Name = "cubeBox";
            cubeBox.Location = new Point(752, 103);
            cubeBox.Size = new Size(176, 23);
            cubeBox.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            cubeBox.DropDownStyle = ComboBoxStyle.DropDownList;
            cubeBox.Items.AddRange(new object[] { "Матовый", "Зеркальный", "Прозрачный" });

            wallLabel.Name = "wallLabel";
            wallLabel.Location = new Point(752, 142);
            wallLabel.Size = new Size(176, 20);
            wallLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            wallLabel.Text = "Зеркальная стена";

            wallBox.Name = "wallBox";
            wallBox.Location = new Point(752, 164);
            wallBox.Size = new Size(176, 23);
            wallBox.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            wallBox.DropDownStyle = ComboBoxStyle.DropDownList;
            wallBox.Items.AddRange(new object[] { "Нет", "Левая", "Правая", "Задняя", "Пол" });

            secondLight.Name = "secondLight";
            secondLight.Location = new Point(752, 208);
            secondLight.Size = new Size(176, 24);
            secondLight.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            secondLight.Text = "Вторая лампа";
            secondLight.CheckedChanged += ChangeLight;

            xLabel.Name = "xLabel";
            xLabel.Location = new Point(752, 247);
            xLabel.Size = new Size(24, 20);
            xLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            xLabel.Text = "X";

            xBox.Name = "xBox";
            xBox.Location = new Point(780, 244);
            xBox.Size = new Size(148, 23);
            xBox.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            xBox.DecimalPlaces = 1;
            xBox.Minimum = -3.9m;
            xBox.Maximum = 3.9m;
            xBox.Increment = 0.5m;
            xBox.Value = 2;

            yLabel.Name = "yLabel";
            yLabel.Location = new Point(752, 279);
            yLabel.Size = new Size(24, 20);
            yLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            yLabel.Text = "Y";

            yBox.Name = "yBox";
            yBox.Location = new Point(780, 276);
            yBox.Size = new Size(148, 23);
            yBox.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            yBox.DecimalPlaces = 1;
            yBox.Minimum = -3.9m;
            yBox.Maximum = 3.9m;
            yBox.Increment = 0.5m;
            yBox.Value = 1;

            zLabel.Name = "zLabel";
            zLabel.Location = new Point(752, 311);
            zLabel.Size = new Size(24, 20);
            zLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            zLabel.Text = "Z";

            zBox.Name = "zBox";
            zBox.Location = new Point(780, 308);
            zBox.Size = new Size(148, 23);
            zBox.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            zBox.DecimalPlaces = 1;
            zBox.Minimum = -3.9m;
            zBox.Maximum = 3.9m;
            zBox.Increment = 0.5m;
            zBox.Value = 2;

            drawButton.Name = "drawButton";
            drawButton.Location = new Point(752, 352);
            drawButton.Size = new Size(176, 32);
            drawButton.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            drawButton.Text = "Нарисовать";
            drawButton.Click += DrawRoom;

            AutoScaleDimensions = new SizeF(7F, 15F);
            AutoScaleMode = AutoScaleMode.Font;
            ClientSize = new Size(944, 604);
            MinimumSize = new Size(660, 520);
            Controls.Add(picture);
            Controls.Add(ballLabel);
            Controls.Add(ballBox);
            Controls.Add(cubeLabel);
            Controls.Add(cubeBox);
            Controls.Add(wallLabel);
            Controls.Add(wallBox);
            Controls.Add(secondLight);
            Controls.Add(xLabel);
            Controls.Add(xBox);
            Controls.Add(yLabel);
            Controls.Add(yBox);
            Controls.Add(zLabel);
            Controls.Add(zBox);
            Controls.Add(drawButton);
            Text = "Корнуэльская комната";
            Shown += DrawRoom;
            ResumeLayout(false);
        }
    }
}
