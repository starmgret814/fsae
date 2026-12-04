#pragma once
#include "Grafico.h"

namespace FSAE
{
    ref class MapaCircuito : Control
    {
        array<PointF>^ puntos;
        array<int>^ sectores;
        List<int>^ curvas;
        array<int>^ hitos;
        array<String^>^ nombresHitos;
        array<Point>^ desplazamientosHitos;
        PointF posicion;
        bool tienePosicion;
        float minX,maxX,minY,maxY;
        Color colorAuto;

        static Color Tono(int sector)
        {
            switch ((sector-1)%3)
            {
            case 0: return Color::FromArgb(99,238,196);
            case 1: return Color::FromArgb(100,177,249);
            default: return Color::FromArgb(255,177,103);
            }
        }

    protected:
        virtual void OnPaint(PaintEventArgs^ e) override
        {
            auto g=e->Graphics;
            float d=g->DpiX/96;
            g->Clear(Tema::Superficie());
            g->SmoothingMode=SmoothingMode::AntiAlias;
            auto marco=gcnew Pen(Tema::Borde());
            auto sombra=gcnew Pen(Tema::Fondo(),8*d);
            auto linea=gcnew Pen(Tema::Acento(),3*d);
            try
            {
                g->DrawRectangle(marco,0,0,Width-1,Height-1);
                Tema::Escribir(g,"Trazado y posición",Tema::Fuerte,Rectangle(Tema::Px(d,12),Tema::Px(d,5),Width-24,Tema::Px(d,24)),
                    Tema::Texto(),TextFormatFlags::VerticalCenter);
                if (!puntos || puntos->Length<2)
                {
                    Tema::Escribir(g,L"Selecciona un circuito",Tema::Normal,Rectangle(4,28,Width-8,Height-28),Tema::Suave(),
                        TextFormatFlags::HorizontalCenter|TextFormatFlags::VerticalCenter);
                    return;
                }
                float w=Width-72*d,h=Height-86*d;
                if (w<16 || h<14) return;
                float escala=Math::Min(w/Math::Max(.1f,maxX-minX),h/Math::Max(.1f,maxY-minY));
                float cx=(minX+maxX)/2,cy=(minY+maxY)/2;
                auto transformados=gcnew array<PointF>(puntos->Length);
                float centroY=Height/2.0f+2*d;
                for (int i=0;i<puntos->Length;++i)
                    transformados[i]=PointF(Width/2.0f+(puntos[i].X-cx)*escala,centroY-(puntos[i].Y-cy)*escala);
                sombra->LineJoin=LineJoin::Round;
                linea->StartCap=LineCap::Round;
                linea->EndCap=LineCap::Round;
                g->DrawLines(sombra,transformados);
                for (int i=1;i<transformados->Length;++i)
                {
                    linea->Color=Tono(sectores[i-1]);
                    g->DrawLine(linea,transformados[i-1],transformados[i]);
                }
                auto meta=transformados[0];
                auto siguiente=transformados[1];
                float dx=siguiente.X-meta.X,dy=siguiente.Y-meta.Y;
                float norma=static_cast<float>(Math::Sqrt(dx*dx+dy*dy));
                if (norma>0)
                {
                    linea->Color=Tema::Texto();
                    float mx=-dy/norma*7*d,my=dx/norma*7*d;
                    g->DrawLine(linea,meta.X-mx,meta.Y-my,meta.X+mx,meta.Y+my);
                    Tema::Escribir(g,"META",Tema::Peque,Rectangle(static_cast<int>(meta.X+5*d),static_cast<int>(meta.Y+10*d),Tema::Px(d,40),Tema::Px(d,14)),
                        Tema::Texto(),TextFormatFlags::Left);
                }
                if (hitos)
                {
                    for (int i=0;i<hitos->Length;++i)
                    {
                        auto p=transformados[hitos[i]], o=PointF(desplazamientosHitos[i].X*d,desplazamientosHitos[i].Y*d);
                        int largo=TextRenderer::MeasureText(nombresHitos[i],Tema::Peque).Width;
                        int x=Math::Max(5,Math::Min(Width-largo-5,static_cast<int>(p.X+o.X)));
                        int y=Math::Max(Tema::Px(d,24),Math::Min(Height-Tema::Px(d,40),static_cast<int>(p.Y+o.Y)));
                        Tema::Escribir(g,nombresHitos[i],Tema::Peque,Rectangle(x,y,largo,Tema::Px(d,16)),Tema::Texto(),TextFormatFlags::Left);
                    }
                }
                else for (int i=0;i<curvas->Count;++i)
                {
                    auto p=transformados[curvas[i]];
                    Tema::Escribir(g,"C"+(i+1).ToString(),Tema::Peque,Rectangle(static_cast<int>(p.X+5*d),static_cast<int>(p.Y-17*d),Tema::Px(d,24),Tema::Px(d,15)),
                        Tema::Suave(),TextFormatFlags::Left);
                }
                if (tienePosicion)
                {
                    auto brocha=gcnew SolidBrush(colorAuto);
                    float x=Width/2.0f+(posicion.X-cx)*escala,y=centroY-(posicion.Y-cy)*escala;
                    try
                    {
                        g->FillEllipse(Brushes::White,x-6*d,y-6*d,12*d,12*d);
                        g->FillEllipse(brocha,x-4*d,y-4*d,8*d,8*d);
                    }
                    finally { delete brocha; }
                }
                int n=Math::Min(sectores[sectores->Length-1],Math::Max(1,Width/Tema::Px(d,43)));
                for (int i=0;i<n;++i)
                    Tema::Escribir(g,"S"+(i+1).ToString(),Tema::Fuerte,Rectangle(Tema::Px(d,12+38*i),Height-Tema::Px(d,24),Tema::Px(d,36),Tema::Px(d,20)),
                        Tono(i+1),TextFormatFlags::VerticalCenter);
            }
            finally { delete marco; delete sombra; delete linea; }
        }

    internal:
        MapaCircuito()
        {
            DoubleBuffered=true;
            ResizeRedraw=true;
            Dock=DockStyle::Fill;
            AccessibleName="Mapa del circuito";
        }

        void Mostrar(DataTable^ geometria, String^ nombre)
        {
            tienePosicion=false;
            puntos=gcnew array<PointF>(geometria->Rows->Count);
            sectores=gcnew array<int>(puntos->Length);
            curvas=gcnew List<int>();
            hitos=nullptr;
            float xMin=Single::PositiveInfinity,xMax=Single::NegativeInfinity,yMin=xMin,yMax=xMax;
            int mejor=-1;
            double maxCurva=0,ultimo=0;
            for (int i=0;i<puntos->Length;++i)
            {
                auto p=geometria->Rows[i];
                puntos[i]=PointF(Convert::ToSingle(p["x_m"]),Convert::ToSingle(p["y_m"]));
                sectores[i]=Convert::ToInt32(p["sector"]);
                xMin=Math::Min(xMin,puntos[i].X); xMax=Math::Max(xMax,puntos[i].X);
                yMin=Math::Min(yMin,puntos[i].Y); yMax=Math::Max(yMax,puntos[i].Y);
                double k=Math::Abs(Convert::ToDouble(p["curvatura_inv_m"]));
                double s=Convert::ToDouble(p["distancia_m"]);
                if (k>=.022 && i+1<puntos->Length)
                {
                    if (k>maxCurva) { mejor=i; maxCurva=k; }
                    ultimo=s;
                }
                else if (mejor>=0 && (s-ultimo>4 || i+1==puntos->Length))
                {
                    curvas->Add(mejor);
                    mejor=-1; maxCurva=0;
                }
            }
            minX=xMin; maxX=xMax; minY=yMin; maxY=yMax;
            array<double>^ distancias=nullptr;
            if (nombre==L"Mónaco")
            {
                distancias=gcnew array<double>{272.02,1327.50,1774.33,3000.10};
                nombresHitos=gcnew array<String^>{L"Sainte Dévote","Loews",L"Túnel","La Rascasse"};
                desplazamientosHitos=gcnew array<Point>{Point(-85,-20),Point(7,-16),Point(-15,9),Point(9,8)};
            }
            else if (nombre=="Interlagos")
            {
                distancias=gcnew array<double>{309.76,626.73,2320.68,3230.93};
                nombresHitos=gcnew array<String^>{"S do Senna","Curva do Sol","Bico de Pato",L"Junção"};
                desplazamientosHitos=gcnew array<Point>{Point(-23,7),Point(7,-20),Point(-19,-17),Point(8,-6)};
            }
            if (distancias && puntos->Length>0)
            {
                // Anclas aproximadas sobre los trazados incluidos.
                hitos=gcnew array<int>(distancias->Length);
                int siguiente=0;
                for (int i=0;i<distancias->Length;++i)
                {
                    while (siguiente+1<puntos->Length &&
                        Convert::ToDouble(geometria->Rows[siguiente]["distancia_m"])<distancias[i]) ++siguiente;
                    hitos[i]=siguiente;
                }
            }
            Invalidate();
        }

        void Marcador(DataRow^ muestra,Color tono)
        {
            tienePosicion=muestra!=nullptr;
            if (muestra) posicion=PointF(Convert::ToSingle(muestra["x_m"]),Convert::ToSingle(muestra["y_m"]));
            colorAuto=tono;
            Invalidate();
        }
    };
}
