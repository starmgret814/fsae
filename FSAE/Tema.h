#pragma once
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Windows::Forms;

namespace FSAE
{
    ref class Tema abstract sealed
    {
    internal:
        static Color Fondo() { return Color::FromArgb(11, 15, 21); }
        static Color Superficie() { return Color::FromArgb(19, 25, 34); }
        static Color Elevada() { return Color::FromArgb(25, 33, 45); }
        static Color Borde() { return Color::FromArgb(43, 54, 69); }
        static Color Texto() { return Color::FromArgb(233, 240, 247); }
        static Color Suave() { return Color::FromArgb(164, 180, 198); }
        static Color Acento() { return Color::FromArgb(82, 232, 186); }
        static Color Activo() { return Color::FromArgb(24, 52, 48); }
        static Color Alerta() { return Color::FromArgb(255, 155, 122); }
        static Color Tipo(String^ tipo)
        {
            if (tipo == "ICE") return Color::FromArgb(255, 111, 123);
            if (tipo == "EV") return Color::FromArgb(89, 175, 255);
            if (tipo == "HEV") return Color::FromArgb(195, 149, 255);
            return Acento();
        }
        static initonly Drawing::Font^ Normal = gcnew Drawing::Font("Segoe UI", 9.0f);
        static initonly Drawing::Font^ Peque = gcnew Drawing::Font("Segoe UI", 8.0f);
        static initonly Drawing::Font^ Fuerte = gcnew Drawing::Font("Segoe UI Semibold", 9.0f);
        static initonly Drawing::Font^ Titulo = gcnew Drawing::Font("Segoe UI Semibold", 19.0f);
        static initonly Drawing::Font^ Valor = gcnew Drawing::Font("Segoe UI Semibold", 15.0f);
        static initonly Drawing::Font^ Marca = gcnew Drawing::Font("Segoe UI", 16.0f, FontStyle::Bold | FontStyle::Italic);

        static int Px(float escala, int valor) { return Math::Max(1, static_cast<int>(Math::Round(escala * valor))); }

        static void Escribir(Graphics^ g, String^ texto, Drawing::Font^ fuente, Rectangle rect, Color color, TextFormatFlags flags)
        {
            if (rect.Width <= 0 || rect.Height <= 0) return;
            TextRenderer::DrawText(g, texto, fuente, rect, color,
                flags | TextFormatFlags::SingleLine | TextFormatFlags::NoPadding | TextFormatFlags::EndEllipsis | TextFormatFlags::NoPrefix);
        }
    };

    ref class BotonApex : Button
    {
    private:
        bool encima, pulsado;
        static void Icono(Graphics^ g, Pen^ p, int icono)
        {
            switch (icono)
            {
            case 0:
                {                 g->DrawRectangle(p, 2, 3, 6, 5); g->DrawRectangle(p, 11, 3, 5, 5);
                g->DrawRectangle(p, 2, 11, 6, 5); g->DrawRectangle(p, 11, 11, 5, 5); break; }
            case 1:
                {                 g->DrawLines(p, gcnew array<Point>{Point(1,12),Point(3,8),Point(6,8),Point(8,5),Point(12,5),Point(14,8),Point(17,9),Point(17,12)});
                g->DrawEllipse(p, 3, 11, 4, 4); g->DrawEllipse(p, 12, 11, 4, 4); g->DrawLine(p, 7, 13, 12, 13); break; }
            case 2:
                {                 g->DrawPolygon(p, gcnew array<Point>{Point(5,3),Point(15,9),Point(5,15)}); break; }
            case 3:
                {                 g->DrawLines(p, gcnew array<Point>{Point(1,10),Point(5,10),Point(7,4),Point(10,14),Point(13,7),Point(17,7)}); break; }
            case 4:
                {                 g->DrawLines(p, gcnew array<Point>{Point(2,6),Point(15,6),Point(12,3)});
                g->DrawLines(p, gcnew array<Point>{Point(16,12),Point(3,12),Point(6,15)}); break; }
            case 5:
                {                 g->DrawLine(p,2,5,16,5); g->DrawLine(p,2,10,16,10); g->DrawLine(p,2,15,16,15);
                g->FillEllipse(Brushes::White,5,3,4,4); g->FillEllipse(Brushes::White,11,8,4,4); g->FillEllipse(Brushes::White,7,13,4,4); break; }
            case 6:
                {                 g->DrawArc(p,2,2,14,14,-86,310); g->DrawLines(p,gcnew array<Point>{Point(9,4),Point(9,9),Point(13,11)}); break; }
            case 7:
                {                 g->DrawEllipse(p,3,2,12,5); g->DrawLine(p,3,5,3,14); g->DrawLine(p,15,5,15,14);
                g->DrawArc(p,3,7,12,5,0,180); g->DrawArc(p,3,11,12,5,0,180); break; }
            case 8:
                { g->DrawPolygon(p,gcnew array<Point>{Point(2,6),Point(6,2),Point(15,3),Point(17,8),Point(12,15),Point(5,16),Point(2,12)}); break; }
            }
        }

    protected:
        virtual void OnMouseEnter(EventArgs^ e) override { encima = true; Invalidate(); Button::OnMouseEnter(e); }
        virtual void OnMouseLeave(EventArgs^ e) override { encima = pulsado = false; Invalidate(); Button::OnMouseLeave(e); }
        virtual void OnMouseDown(MouseEventArgs^ e) override { pulsado = true; Invalidate(); Button::OnMouseDown(e); }
        virtual void OnMouseUp(MouseEventArgs^ e) override { pulsado = false; Invalidate(); Button::OnMouseUp(e); }
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            auto g = e->Graphics;
            float d = g->DpiX / 96.0f;
            g->SmoothingMode = SmoothingMode::AntiAlias;
            Color fondo = Indice >= 0 ? Tema::Superficie() : Tema::Elevada();
            Color tinta = Enabled ? Tema::Texto() : Tema::Suave();
            if (Activo) { fondo = Tema::Activo(); tinta = Tema::Acento(); }
            if (Principal && Enabled) { fondo = Color::FromArgb(90, 232, 186); tinta = Tema::Fondo(); }
            if (encima && Enabled && !Principal) fondo = pulsado ? Tema::Borde() : Tema::Elevada();
            if (pulsado && Principal && Enabled) fondo = Color::FromArgb(63, 201, 158);
            g->Clear(fondo);
            auto linea = gcnew Pen(Focused ? Tema::Acento() : Tema::Borde());
            auto brocha = gcnew SolidBrush(Tema::Acento());
            try
            {
                if (Signo != 0)
                {
                    int x=Width/2, y=Height/2, a=Tema::Px(d,3);
                    auto flecha=gcnew Pen(Enabled ? Tema::Texto() : Tema::Borde());
                    try { g->DrawLines(flecha,gcnew array<Point>{Point(x-a,y+Signo*2),Point(x,y-Signo*2),Point(x+a,y+Signo*2)}); }
                    finally { delete flecha; }
                    return;
                }
                if (Indice < 0 && !Principal || Focused) g->DrawRectangle(linea,0,0,Width-1,Height-1);
                if (Activo && Indice >= 0) g->FillRectangle(brocha,0,0,Tema::Px(d,3),Height);
                int x = Tema::Px(d,10);
                if (Indice >= 0)
                {
                    auto trazo = gcnew Pen(tinta,1.35f);
                    auto previo = g->Save();
                    g->TranslateTransform(static_cast<float>(x), (Height - 18*d)/2);
                    g->ScaleTransform(d,d);
                    try { Icono(g,trazo,Indice); }
                    finally { g->Restore(previo); delete trazo; }
                    x += Tema::Px(d,30);
                }
                Tema::Escribir(g,Text,Tema::Fuerte,Rectangle(x,0,Width-x-Tema::Px(d,8),Height),tinta,
                    TextFormatFlags::VerticalCenter | (Indice < 0 ? TextFormatFlags::HorizontalCenter : TextFormatFlags::Left));
            }
            finally { delete linea; delete brocha; }
        }

    internal:
        int Indice = -1;
        int Signo;
        bool Activo, Principal;
        BotonApex()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
            FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            Font = Tema::Fuerte;
            Cursor = Cursors::Hand;
            UseVisualStyleBackColor = false;
        }
    };

    ref class SelectorApex : ComboBox
    {
    protected:
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            auto g = e->Graphics;
            auto d = g->DpiX / 96;
            g->SmoothingMode = SmoothingMode::AntiAlias;
            g->Clear(Tema::Elevada());
            auto p = gcnew Pen(Focused ? Tema::Acento() : Tema::Borde(),1);
            auto flecha = gcnew Pen(Tema::Suave(),1);
            int lateral = Tema::Px(d,25), x = Width - lateral/2, y = Height/2;
            try
            {
                g->DrawRectangle(p,0,0,Width-1,Height-1);
                g->DrawLines(flecha,gcnew array<Point>{Point(x-4,y-2),Point(x,y+2),Point(x+4,y-2)});
            }
            finally { delete p; delete flecha; }
            String^ texto=GetItemText(SelectedItem);
            texto=texto->Replace(" / Configuracion base"," / Base")->Replace(L" / Configuración base"," / Base");
            Tema::Escribir(g,texto,Font,Rectangle(8,0,Width-lateral-11,Height),Tema::Texto(),TextFormatFlags::VerticalCenter);
        }
        virtual void OnDrawItem(DrawItemEventArgs^ e) override
        {
            if (e->Index < 0) return;
            auto bg = gcnew SolidBrush((e->State & DrawItemState::Selected) == DrawItemState::Selected ? Tema::Activo() : Tema::Elevada());
            try { e->Graphics->FillRectangle(bg,e->Bounds); }
            finally { delete bg; }
            auto rect = e->Bounds;
            rect.Inflate(-6,0);
            Tema::Escribir(e->Graphics,GetItemText(Items[e->Index]),Font,rect,Tema::Texto(),TextFormatFlags::VerticalCenter);
        }
        virtual void OnSelectedIndexChanged(EventArgs^ e) override
        {
            AccessibleDescription=GetItemText(SelectedItem);
            ComboBox::OnSelectedIndexChanged(e);
            Invalidate();
        }
    internal:
        SelectorApex()
        {
            SetStyle(ControlStyles::UserPaint | ControlStyles::OptimizedDoubleBuffer | ControlStyles::ResizeRedraw,true);
            DropDownStyle = ComboBoxStyle::DropDownList;
            FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            DrawMode = System::Windows::Forms::DrawMode::OwnerDrawFixed;
            BackColor = Tema::Elevada();
            ForeColor = Tema::Texto();
            Font = Tema::Normal;
            IntegralHeight = false;
        }
    };

    ref class CampoNumero : NumericUpDown
    {
        Control^ editor;
        BotonApex^ arriba;
        BotonApex^ abajo;
        void Aumentar(Object^, EventArgs^) { UpButton(); }
        void Reducir(Object^, EventArgs^) { DownButton(); }
    internal:
        CampoNumero()
        {
            Font = Tema::Normal;
            BackColor = Tema::Elevada();
            ForeColor = Tema::Texto();
            BorderStyle = System::Windows::Forms::BorderStyle::None;
            Controls[0]->Visible = false;
            editor=Controls[1];
            arriba=gcnew BotonApex();
            abajo=gcnew BotonApex();
            arriba->Signo=1;
            abajo->Signo=-1;
            arriba->AccessibleName="Aumentar";
            abajo->AccessibleName="Reducir";
            arriba->TabStop=false;
            abajo->TabStop=false;
            arriba->Click+=gcnew EventHandler(this,&CampoNumero::Aumentar);
            abajo->Click+=gcnew EventHandler(this,&CampoNumero::Reducir);
            Controls->Add(arriba);
            Controls->Add(abajo);
            TextAlign = HorizontalAlignment::Center;
        }
    protected:
        virtual void OnLayout(LayoutEventArgs^ e) override
        {
            NumericUpDown::OnLayout(e);
            if (!editor || !arriba || !abajo) return;
            int w=Math::Max(12,Height*2/3), h=Math::Max(1,Height/2);
            editor->Bounds=Rectangle(1,1,Math::Max(1,ClientSize.Width-w-2),Math::Max(1,ClientSize.Height-2));
            arriba->Bounds=Rectangle(ClientSize.Width-w,0,w,h);
            abajo->Bounds=Rectangle(ClientSize.Width-w,h,w,Height-h);
        }
    };

    ref class SuperficieApex : Panel
    {
    internal:
        SuperficieApex()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
            BackColor = Tema::Superficie();
            Dock = DockStyle::Fill;
        }
    protected:
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            Panel::OnPaint(e);
            auto borde = gcnew Pen(Tema::Borde());
            try { e->Graphics->DrawRectangle(borde,0,0,Width-1,Height-1); }
            finally { delete borde; }
        }
    };

    ref class Indicador : Control
    {
        String^ etiqueta;
        String^ dato;
        Color tono;
    internal:
        Indicador(String^ nombre, String^ valor, Color color) : etiqueta(nombre), dato(valor), tono(color)
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
            Dock = DockStyle::Fill;
            BackColor = Tema::Superficie();
            AccessibleName = nombre;
            AccessibleDescription = valor;
        }
    protected:
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            auto g=e->Graphics;
            float d=g->DpiX/96;
            auto borde=gcnew Pen(Tema::Borde());
            auto marca=gcnew SolidBrush(tono);
            int x=Tema::Px(d,13);
            try
            {
                g->DrawRectangle(borde,0,0,Width-1,Height-1);
                g->FillRectangle(marca,0,Tema::Px(d,8),Tema::Px(d,2),Tema::Px(d,11));
                if (Height<Tema::Px(d,42))
                {
                    int ancho=Math::Max(1,(Width-2*x)*2/5);
                    Tema::Escribir(g,etiqueta,Tema::Peque,Rectangle(x,0,ancho,Height),Tema::Suave(),TextFormatFlags::VerticalCenter);
                    Tema::Escribir(g,dato,Tema::Fuerte,Rectangle(x+ancho,0,Width-2*x-ancho,Height),Tema::Texto(),
                        TextFormatFlags::VerticalCenter | TextFormatFlags::Right);
                }
                else
                {
                    int inicio=Tema::Px(d,3);
                    int altoEtiqueta=Tema::Px(d,16);
                    Tema::Escribir(g,etiqueta,Tema::Peque,Rectangle(x,inicio,Width-x-6,altoEtiqueta),Tema::Suave(),TextFormatFlags::VerticalCenter);
                    auto fuente=TextRenderer::MeasureText(dato,Tema::Valor).Width>Width-x-6 ? Tema::Fuerte : Tema::Valor;
                    Tema::Escribir(g,dato,fuente,Rectangle(x,inicio+altoEtiqueta,Width-x-6,Height-inicio-altoEtiqueta-3),
                        Tema::Texto(),TextFormatFlags::VerticalCenter);
                }
            }
            finally { delete borde; delete marca; }
        }
    };
}

