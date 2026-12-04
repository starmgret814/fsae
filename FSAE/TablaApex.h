#pragma once
#include "Tema.h"

namespace FSAE
{
    ref class TablaApex;
    ref class BarraTabla : Control
    {
        TablaApex^ tabla;
        bool vertical;
        int longitud, estimado, actual;
        Rectangle Pulgar();
        void Mover(int pixel);
    protected:
        virtual void OnPaint(PaintEventArgs^ e) override;
        virtual void OnMouseDown(MouseEventArgs^ e) override;
        virtual void OnMouseMove(MouseEventArgs^ e) override;
        virtual void OnMouseUp(MouseEventArgs^ e) override { Capture=false; Control::OnMouseUp(e); }
    internal:
        BarraTabla(TablaApex^ origen, bool ejeVertical);
        void Estado(int total, int vista, int posicion);
    };

    ref class TablaApex : DataGridView
    {
        BarraTabla^ vertical;
        BarraTabla^ horizontal;
    protected:
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            DataGridView::OnPaint(e);
            if (Rows->Count==0)
                Tema::Escribir(e->Graphics,L"Sin registros para esta vista",Tema::Normal,Rectangle(5,ColumnHeadersHeight,Width-10,Height-ColumnHeadersHeight),
                    Tema::Suave(),TextFormatFlags::HorizontalCenter | TextFormatFlags::VerticalCenter);
        }
        virtual void OnMouseWheel(MouseEventArgs^ e) override
        {
            if (RowCount == 0) return;
            int inicio = Math::Max(0,FirstDisplayedScrollingRowIndex);
            Mover(true,inicio - 3*Math::Sign(e->Delta));
        }
        virtual void OnScroll(ScrollEventArgs^ e) override { DataGridView::OnScroll(e); ActualizarBarras(); }
        virtual void OnSizeChanged(EventArgs^ e) override { DataGridView::OnSizeChanged(e); ActualizarBarras(); }
        virtual void OnCellFormatting(DataGridViewCellFormattingEventArgs^ e) override
        {
            DataGridView::OnCellFormatting(e);
            if (Columns[e->ColumnIndex]->Name != "tipo" || e->Value == nullptr) return;
            e->CellStyle->ForeColor = Tema::Tipo(Convert::ToString(e->Value));
            e->CellStyle->SelectionForeColor = e->CellStyle->ForeColor;
        }
    internal:
        TablaApex()
        {
            DoubleBuffered = true;
            Dock = DockStyle::Fill;
            ReadOnly = true;
            AllowUserToAddRows = false;
            AllowUserToDeleteRows = false;
            AllowUserToResizeRows = false;
            MultiSelect = false;
            RowHeadersVisible = false;
            SelectionMode = DataGridViewSelectionMode::FullRowSelect;
            AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::DisplayedCells;
            BorderStyle = System::Windows::Forms::BorderStyle::None;
            ScrollBars = System::Windows::Forms::ScrollBars::None;
            BackgroundColor = Tema::Superficie();
            GridColor = Tema::Borde();
            Font = Tema::Normal;
            CellBorderStyle = DataGridViewCellBorderStyle::SingleHorizontal;
            ColumnHeadersBorderStyle = DataGridViewHeaderBorderStyle::None;
            ColumnHeadersHeightSizeMode = DataGridViewColumnHeadersHeightSizeMode::DisableResizing;
            EnableHeadersVisualStyles = false;
            ColumnHeadersDefaultCellStyle->BackColor = Tema::Elevada();
            ColumnHeadersDefaultCellStyle->ForeColor = Tema::Suave();
            ColumnHeadersDefaultCellStyle->SelectionBackColor = Tema::Elevada();
            ColumnHeadersDefaultCellStyle->SelectionForeColor = Tema::Texto();
            ColumnHeadersDefaultCellStyle->Font = Tema::Fuerte;
            ColumnHeadersDefaultCellStyle->Padding = Windows::Forms::Padding(6,0,8,0);
            RowsDefaultCellStyle->BackColor = Tema::Superficie();
            RowsDefaultCellStyle->ForeColor = Tema::Texto();
            RowsDefaultCellStyle->SelectionBackColor = Tema::Activo();
            RowsDefaultCellStyle->SelectionForeColor = Tema::Texto();
            AlternatingRowsDefaultCellStyle->BackColor = Color::FromArgb(22,29,39);
            DefaultCellStyle->Padding = Windows::Forms::Padding(6,0,8,0);
            DefaultCellStyle->NullValue = L"—";
            DefaultCellStyle->Format = "0.###";
        }

        Control^ Contenedor(float escala)
        {
            auto panel = gcnew SuperficieApex();
            panel->Padding = Windows::Forms::Padding(1);
            panel->Controls->Add(this);
            vertical=gcnew BarraTabla(this,true);
            horizontal=gcnew BarraTabla(this,false);
            vertical->Width=Tema::Px(escala,9);
            horizontal->Height=Tema::Px(escala,9);
            panel->Controls->Add(vertical);
            panel->Controls->Add(horizontal);
            ColumnHeadersHeight = Tema::Px(escala,29);
            RowTemplate->Height = Tema::Px(escala,25);
            return panel;
        }

        void ActualizarBarras()
        {
            if (!vertical || !horizontal || IsDisposed) return;
            int filas=Math::Max(1,(ClientSize.Height-ColumnHeadersHeight)/Math::Max(1,RowTemplate->Height));
            vertical->Estado(RowCount,filas,Math::Max(0,FirstDisplayedScrollingRowIndex));
            int ancho=Columns->GetColumnsWidth(DataGridViewElementStates::Visible);
            horizontal->Estado(ancho,ClientSize.Width,HorizontalScrollingOffset);
        }

        void Mover(bool ejeVertical, int valor)
        {
            if (ejeVertical && RowCount)
            {
                int vista=Math::Max(1,(ClientSize.Height-ColumnHeadersHeight)/Math::Max(1,RowTemplate->Height));
                FirstDisplayedScrollingRowIndex=Math::Max(0,Math::Min(RowCount-vista,valor));
            }
            else if (!ejeVertical)
                HorizontalScrollingOffset=Math::Max(0,Math::Min(Columns->GetColumnsWidth(DataGridViewElementStates::Visible)-ClientSize.Width,valor));
            ActualizarBarras();
        }
    };

    inline BarraTabla::BarraTabla(TablaApex^ origen, bool ejeVertical) : tabla(origen), vertical(ejeVertical)
    {
        Dock = vertical ? DockStyle::Right : DockStyle::Bottom;
        BackColor = Tema::Superficie();
        Visible = false;
        Cursor = Cursors::Hand;
        DoubleBuffered = true;
        ResizeRedraw = true;
    }

    inline void BarraTabla::Estado(int total, int vista, int posicion)
    {
        longitud = total;
        estimado = vista;
        actual = posicion;
        bool necesaria = total > vista && vista > 0;
        if (Visible != necesaria) Visible = necesaria;
        Invalidate();
    }

    inline Rectangle BarraTabla::Pulgar()
    {
        int pista = vertical ? Height : Width;
        if (pista <= 0 || longitud <= estimado) return Rectangle::Empty;
        int largo = Math::Min(pista,Math::Max(14,static_cast<int>(static_cast<double>(pista)*estimado/longitud)));
        int origen = static_cast<int>((pista-largo)*static_cast<double>(actual)/(longitud-estimado));
        return vertical ? Rectangle(2,origen,Math::Max(1,Width-4),largo) : Rectangle(origen,2,largo,Math::Max(1,Height-4));
    }

    inline void BarraTabla::OnPaint(PaintEventArgs^ e)
    {
        auto pincel=gcnew SolidBrush(Color::FromArgb(82,102,123));
        try { e->Graphics->FillRectangle(pincel,Pulgar()); }
        finally { delete pincel; }
    }

    inline void BarraTabla::Mover(int pixel)
    {
        auto p=Pulgar();
        int largo=vertical ? p.Height : p.Width;
        int pista=(vertical ? Height : Width)-largo;
        if (pista > 0) tabla->Mover(vertical,static_cast<int>((pixel-largo/2.0)*(longitud-estimado)/pista + .5));
    }

    inline void BarraTabla::OnMouseDown(MouseEventArgs^ e)
    {
        if (e->Button == Windows::Forms::MouseButtons::Left) { Capture=true; Mover(vertical ? e->Y : e->X); }
        Control::OnMouseDown(e);
    }

    inline void BarraTabla::OnMouseMove(MouseEventArgs^ e)
    {
        if (e->Button == Windows::Forms::MouseButtons::Left) Mover(vertical ? e->Y : e->X);
        else Capture=false;
        Control::OnMouseMove(e);
    }
}
