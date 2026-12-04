#pragma once
#include "Tema.h"
#include "Repositorio.h"

namespace FSAE
{
    ref class SerieGrafica
    {
    internal:
        String^ nombre;
        Color color;
        List<PointF>^ puntos = gcnew List<PointF>();
        SerieGrafica(String^ etiqueta, Color tono) : nombre(etiqueta), color(tono) {}
    };

    ref class CursorGrafico
    {
    internal:
        float x = Single::NaN, inicio = Single::NaN, fin = Single::NaN;
        bool fijado;
        event EventHandler^ Cambiado;
        void Actualizar() { Cambiado(this,EventArgs::Empty); }
        void Reiniciar() { x=inicio=fin=Single::NaN; fijado=false; Actualizar(); }
    };

    ref class Grafico : Control
    {
        List<SerieGrafica^>^ series = gcnew List<SerieGrafica^>();
        String^ ejeX;
        String^ ejeY;
        array<String^>^ categorias;
        float minX, maxX, minY, maxY;
        float izq, der, piso, techo;
        RectangleF caja;
        CursorGrafico^ estado;
        EventHandler^ suscripcion;

        static float Paso(float rango, int n)
        {
            double bruto = rango/Math::Max(1,n);
            if (bruto <= 0) return 1;
            double base = Math::Pow(10,Math::Floor(Math::Log10(bruto)));
            double razon = bruto/base;
            return static_cast<float>(base * (razon <= 1 ? 1 : razon <= 2 ? 2 : razon <= 2.5 ? 2.5 : razon <= 5 ? 5 : 10));
        }

        static String^ Rotulo(float valor, float paso)
        {
            if (Math::Abs(valor) < paso / 1000) valor = 0;
            if (Math::Abs(valor) >= 1e7f || (Math::Abs(valor) > 0 && Math::Abs(valor) < 0.00001f))
                return valor.ToString("0.##E+0");
            return valor.ToString("0.#####");
        }

        PointF Coordenada(PointF p)
        {
            return PointF(caja.Left+(p.X-izq)*caja.Width/(der-izq),caja.Bottom-(p.Y-piso)*caja.Height/(techo-piso));
        }
        float ValorX(float pixel) { return izq + (der-izq)*(pixel-caja.Left)/caja.Width; }
        void CursorCambiado(Object^, EventArgs^) { Invalidate(); }

        static int Buscar(List<PointF>^ puntos, float x)
        {
            int inf=0, sup=puntos->Count;
            while (inf < sup)
            {
                int medio=inf + (sup-inf)/2;
                if (puntos[medio].X < x) inf=medio+1;
                else sup=medio;
            }
            return inf;
        }

        static float Instantaneo(List<PointF>^ puntos, float x)
        {
            if (x < puntos[0].X || x > puntos[puntos->Count-1].X) return Single::NaN;
            int i=Buscar(puntos,x);
            if (i == 0 || puntos[i].X == x) return puntos[i].Y;
            PointF a=puntos[i-1], b=puntos[i];
            return a.Y+(b.Y-a.Y)*(x-a.X)/(b.X-a.X);
        }

        void Trazar(Graphics^ g, SerieGrafica^ serie, float escala)
        {
            auto pluma=gcnew Pen(serie->color,1.7f*escala);
            auto relleno=gcnew SolidBrush(serie->color);
            try
            {
                if (categorias != nullptr)
                {
                    float barra=Math::Min(48*escala,caja.Width/Math::Max(1,categorias->Length)*.55f);
                    for each (PointF muestra in serie->puntos)
                    {
                        auto p=Coordenada(muestra);
                        auto base=Coordenada(PointF(muestra.X,0));
                        g->FillRectangle(relleno,p.X-barra/2,Math::Min(base.Y,p.Y),barra,Math::Max(1.0f,Math::Abs(base.Y-p.Y)));
                    }
                    return;
                }
                auto puntos=serie->puntos;
                int desde=Math::Max(0,Buscar(puntos,izq)-1), hasta=Math::Min(puntos->Count,Buscar(puntos,der)+1);
                auto linea=gcnew List<PointF>(Math::Min(hasta-desde,static_cast<int>(caja.Width)*4+8));
                // Conserva extremos de cada grupo cuando hay más muestras que píxeles.
                int bloque=Math::Max(1,(hasta-desde)/Math::Max(1,static_cast<int>(caja.Width*2)));
                for (int i=desde; i<hasta; i+=bloque)
                {
                    int minimo=i, maximo=i, limite=Math::Min(hasta,i+bloque);
                    for (int j=i+1;j<limite;++j)
                    {
                        if (puntos[j].Y < puntos[minimo].Y) minimo=j;
                        if (puntos[j].Y > puntos[maximo].Y) maximo=j;
                    }
                    linea->Add(Coordenada(puntos[Math::Min(minimo,maximo)]));
                    if (minimo != maximo) linea->Add(Coordenada(puntos[Math::Max(minimo,maximo)]));
                }
                if (linea->Count > 1) g->DrawLines(pluma,linea->ToArray());
                if (Marcas || linea->Count == 1)
                    for each(PointF punto in linea) g->FillEllipse(relleno,punto.X-3*escala,punto.Y-3*escala,6*escala,6*escala);
                if (!Single::IsNaN(estado->x) && estado->x >= izq && estado->x <= der)
                {
                    float y=Instantaneo(puntos,estado->x);
                    if (!Single::IsNaN(y))
                    {
                        auto p=Coordenada(PointF(estado->x,y));
                        g->FillEllipse(relleno,p.X-3*escala,p.Y-3*escala,6*escala,6*escala);
                    }
                }
            }
            finally { delete pluma; delete relleno; }
        }

    protected:
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            auto g=e->Graphics;
            auto d=g->DpiX/96;
            g->Clear(Tema::Superficie());
            g->SmoothingMode=SmoothingMode::AntiAlias;
            auto borde=gcnew Pen(Tema::Borde());
            try
            {
                g->DrawRectangle(borde,0,0,Width-1,Height-1);
                bool compacto=Height<Tema::Px(d,155);
                int margen=Tema::Px(d,56), derecha=Tema::Px(d,18), alto=Tema::Px(d,compacto ? 43 : 56);
                int inferior=Tema::Px(d,compacto && categorias!=nullptr ? 20 : 30);
                caja=RectangleF(static_cast<float>(margen),static_cast<float>(alto),static_cast<float>(Width-margen-derecha),static_cast<float>(Height-alto-inferior));
                Tema::Escribir(g,compacto && series->Count ? Titulo+" · "+ejeY : Titulo,Tema::Fuerte,
                    Rectangle(Tema::Px(d,12),Tema::Px(d,5),Width-Tema::Px(d,24),Tema::Px(d,20)),
                    Tema::Texto(),TextFormatFlags::VerticalCenter);
                if (series->Count==0 || caja.Width<40 || caja.Height<12)
                {
                    if (series->Count==0) Tema::Escribir(g,Vacio,Tema::Normal,Rectangle(12,24,Width-24,Height-28),
                        Tema::Suave(),TextFormatFlags::HorizontalCenter|TextFormatFlags::VerticalCenter);
                    return;
                }
                bool zoom=categorias==nullptr && !Single::IsNaN(estado->inicio);
                izq=zoom ? estado->inicio : minX;
                der=zoom ? estado->fin : maxX;
                float pasoY=Paso(maxY-minY,Math::Max(2,static_cast<int>(caja.Height/(23*d))));
                piso=static_cast<float>(Math::Floor(minY/pasoY)*pasoY);
                techo=static_cast<float>(Math::Ceiling(maxY/pasoY)*pasoY);
                if (techo <= piso) techo=piso+pasoY;
                float pasoX=Paso(der-izq,Math::Max(2,static_cast<int>(caja.Width/(78*d))));
                int altoTexto=Tema::Px(d,15);
                for (int k=0;k<40;++k)
                {
                    float v=piso+k*pasoY;
                    if (v > techo+pasoY/1000) break;
                    float yy=Coordenada(PointF(izq,v)).Y;
                    g->DrawLine(borde,caja.Left,yy,caja.Right,yy);
                    Tema::Escribir(g,Rotulo(v,pasoY),Tema::Peque,Rectangle(4,static_cast<int>(yy)-altoTexto/2,margen-10,altoTexto),
                        Tema::Suave(),TextFormatFlags::Right|TextFormatFlags::VerticalCenter);
                }
                if (categorias == nullptr)
                    for (int k=0;k<40;++k)
                    {
                        float v=static_cast<float>((Math::Ceiling(izq/pasoX-1e-6)+k)*pasoX);
                        if (v>der+pasoX/1000) break;
                        float xx=Coordenada(PointF(v,piso)).X;
                        g->DrawLine(borde,xx,caja.Top,xx,caja.Bottom);
                        int centro= Math::Min(Width-Tema::Px(d,29),Math::Max(Tema::Px(d,29),static_cast<int>(xx)));
                        Tema::Escribir(g,Rotulo(v,pasoX),Tema::Peque,Rectangle(centro-Tema::Px(d,28),static_cast<int>(caja.Bottom)+3,Tema::Px(d,56),altoTexto),
                            Tema::Suave(),TextFormatFlags::HorizontalCenter);
                    }
                else
                    for (int i=0;i<categorias->Length;++i)
                    {
                        int ancho=static_cast<int>(caja.Width/categorias->Length);
                        int cx=static_cast<int>(Coordenada(PointF(static_cast<float>(i),0)).X);
                        Tema::Escribir(g,categorias[i],Tema::Peque,Rectangle(cx-ancho/2,static_cast<int>(caja.Bottom)+3,ancho,altoTexto),
                            Tema::Suave(),TextFormatFlags::HorizontalCenter);
                    }

                if (!compacto) Tema::Escribir(g,ejeY,Tema::Peque,Rectangle(10,Tema::Px(d,37),Width-20,altoTexto),Tema::Suave(),TextFormatFlags::Left);
                if (!compacto || categorias==nullptr)
                    Tema::Escribir(g,ejeX,Tema::Peque,Rectangle(12,Height-altoTexto-1,Width-24,altoTexto),Tema::Suave(),TextFormatFlags::Right);
                auto clip=g->Save();
                g->SetClip(caja);
                try
                {
                    if (categorias==nullptr && !Single::IsNaN(estado->x) && estado->x>=izq && estado->x<=der)
                    {
                        auto guia=gcnew Pen(Tema::Suave());
                        guia->DashStyle=DashStyle::Dash;
                        float xx=Coordenada(PointF(estado->x,piso)).X;
                        try { g->DrawLine(guia,xx,caja.Top,xx,caja.Bottom); } finally { delete guia; }
                    }
                    for each(SerieGrafica^ serie in series) Trazar(g,serie,d);
                }
                finally { g->Restore(clip); }

                bool cursor=categorias==nullptr && !Single::IsNaN(estado->x);
                int x=Tema::Px(d,12), anchoLeyenda=Math::Max(1,(Width-2*x)/(series->Count+(cursor ? 1 : 0)));
                if (cursor)
                {
                    Tema::Escribir(g,estado->x.ToString("0.###")+" "+UnidadCursor,Tema::Peque,Rectangle(x,Tema::Px(d,24),anchoLeyenda,altoTexto),
                        Tema::Texto(),TextFormatFlags::VerticalCenter);
                    x+=anchoLeyenda;
                }
                for each(SerieGrafica^ serie in series)
                {
                    float valor=cursor ? Instantaneo(serie->puntos,estado->x) : Single::NaN;
                    String^ etiqueta=serie->nombre;
                    if (cursor) etiqueta += Single::IsNaN(valor) ? L"  —" : "  "+valor.ToString("0.###");
                    auto brocha=gcnew SolidBrush(serie->color);
                    try { g->FillEllipse(brocha,x,Tema::Px(d,28),Tema::Px(d,6),Tema::Px(d,6)); }
                    finally { delete brocha; }
                    Tema::Escribir(g,etiqueta,Tema::Peque,Rectangle(x+Tema::Px(d,11),Tema::Px(d,23),anchoLeyenda-Tema::Px(d,13),altoTexto),
                        serie->color,TextFormatFlags::VerticalCenter);
                    x+=anchoLeyenda;
                }
            }
            finally { delete borde; }
        }

        virtual void OnMouseMove(MouseEventArgs^ e) override
        {
            Control::OnMouseMove(e);
            if (series->Count && categorias == nullptr && !estado->fijado && caja.Contains(static_cast<float>(e->X),static_cast<float>(e->Y)))
            {
                estado->x=ValorX(static_cast<float>(e->X));
                estado->Actualizar();
            }
        }
        virtual void OnMouseLeave(EventArgs^ e) override
        {
            Control::OnMouseLeave(e);
            if (!estado->fijado) { estado->x=Single::NaN; estado->Actualizar(); }
        }
        virtual void OnMouseClick(MouseEventArgs^ e) override
        {
            Control::OnMouseClick(e);
            if (categorias != nullptr || !series->Count || !caja.Contains(static_cast<float>(e->X),static_cast<float>(e->Y))) return;
            Focus();
            if (e->Button == Windows::Forms::MouseButtons::Right) { estado->Reiniciar(); return; }
            if (e->Button != Windows::Forms::MouseButtons::Left) return;
            estado->fijado=!estado->fijado;
            estado->x=ValorX(static_cast<float>(e->X));
            estado->Actualizar();
        }
        virtual void OnMouseWheel(MouseEventArgs^ e) override
        {
            Control::OnMouseWheel(e);
            if (categorias != nullptr || !series->Count || caja.Width <= 0 || e->Delta==0) return;
            float foco=Math::Max(izq,Math::Min(der,ValorX(static_cast<float>(e->X))));
            float ancho=der-izq;
            float nuevo=Math::Max((maxX-minX)/100,Math::Min(maxX-minX,ancho*(e->Delta>0 ? .78f : 1.28f)));
            float inicio=foco-nuevo*(foco-izq)/ancho;
            estado->inicio=Math::Max(minX,Math::Min(maxX-nuevo,inicio));
            estado->fin=estado->inicio+nuevo;
            estado->Actualizar();
        }
        virtual void OnKeyDown(KeyEventArgs^ e) override
        {
            Control::OnKeyDown(e);
            if (e->KeyCode==Keys::Escape) estado->Reiniciar();
            if (!series->Count || categorias!=nullptr || (e->KeyCode!=Keys::Right && e->KeyCode!=Keys::Left)) return;
            float x=Single::IsNaN(estado->x) ? izq : estado->x;
            estado->x=Math::Max(izq,Math::Min(der,x+(der-izq)*.02f*(e->KeyCode==Keys::Right ? 1 : -1)));
            estado->fijado=true;
            estado->Actualizar();
            e->Handled=true;
        }

    internal:
        String^ Titulo = "";
        String^ Vacio = L"Sin datos para esta selección";
        String^ UnidadCursor = "s";
        bool Marcas;
        bool BaseCero=true;
        Grafico()
        {
            DoubleBuffered=true;
            ResizeRedraw=true;
            SetStyle(ControlStyles::Selectable,true);
            TabStop=true;
            BackColor=Tema::Superficie();
            Dock=DockStyle::Fill;
            suscripcion=gcnew EventHandler(this,&Grafico::CursorCambiado);
            Vincular(gcnew CursorGrafico());
        }
        ~Grafico() { if (estado) estado->Cambiado-=suscripcion; }
        static Color ColorTipo(String^ tipo) { return Tema::Tipo(tipo); }
        void Vincular(CursorGrafico^ otro)
        {
            if (estado) estado->Cambiado-=suscripcion;
            estado=otro;
            estado->Cambiado+=suscripcion;
        }
        void Restablecer() { estado->Reiniciar(); }

        void Mostrar(List<SerieGrafica^>^ datos, String^ x, String^ y, array<String^>^ grupos)
        {
            series->Clear();
            ejeX=x;
            ejeY=y;
            categorias=grupos;
            minX=Single::PositiveInfinity;
            maxX=Single::NegativeInfinity;
            minY=BaseCero ? 0 : Single::PositiveInfinity;
            maxY=BaseCero ? 0 : Single::NegativeInfinity;
            for each(SerieGrafica^ serie in datos)
            {
                if (!serie->puntos->Count) continue;
                series->Add(serie);
                for each(PointF p in serie->puntos)
                {
                    minX=Math::Min(minX,p.X); maxX=Math::Max(maxX,p.X);
                    minY=Math::Min(minY,p.Y); maxY=Math::Max(maxY,p.Y);
                }
            }
            if (grupos != nullptr) { minX=-.5f; maxX=grupos->Length-.5f; }
            if (minX==maxX) { minX-=.5f; maxX+=.5f; }
            if (series->Count)
            {
                float margen=(maxY-minY)*.04f;
                if (minY==maxY)
                {
                    margen=BaseCero ? 1 : Math::Max(.001f,Math::Abs(maxY)*.002f);
                    maxY+=margen;
                }
                else maxY+=margen;
                if (!BaseCero) minY-=margen;
            }
            if (series->Count && grupos==nullptr && !Single::IsNaN(estado->inicio)
                && (estado->inicio<minX-.0001f || estado->fin>maxX+.0001f)) estado->Reiniciar();
            Invalidate();
        }
    };
}

