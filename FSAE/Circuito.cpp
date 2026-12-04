#include "Circuito.h"

namespace FSAE
{
    namespace
    {
        struct XY { double x, y; };

        XY xy(CoordenadaPista p) { return {p.x,p.y}; }
        XY operator+(XY a, XY b) { return {a.x+b.x,a.y+b.y}; }
        XY operator-(XY a, XY b) { return {a.x-b.x,a.y-b.y}; }
        XY operator*(XY a, double t) { return {a.x*t,a.y*t}; }
        double norma(XY a) { return std::hypot(a.x,a.y); }
        double cruz(XY a, XY b) { return a.x*b.y-a.y*b.x; }
        double punto(XY a, XY b) { return a.x*b.x+a.y*b.y; }

        bool interseca(XY a, XY b, XY c, XY d)
        {
            constexpr double tol=1e-8;
            if (std::max(a.x,b.x)+tol<std::min(c.x,d.x) || std::max(c.x,d.x)+tol<std::min(a.x,b.x)
                || std::max(a.y,b.y)+tol<std::min(c.y,d.y) || std::max(c.y,d.y)+tol<std::min(a.y,b.y)) return false;
            double u=cruz(b-a,c-a), v=cruz(b-a,d-a), w=cruz(d-c,a-c), z=cruz(d-c,b-c);
            return ((u<=tol && v>=-tol) || (v<=tol && u>=-tol))
                && ((w<=tol && z>=-tol) || (z<=tol && w>=-tol));
        }
    }

    Circuito::Circuito(const std::vector<CoordenadaPista>& coordenadas)
    {
        if (coordenadas.size()<13 || coordenadas.size()>4097)
            throw std::invalid_argument("La trayectoria requiere entre 12 y 4096 puntos mas el cierre.");
        auto final=coordenadas.back(), primero=coordenadas.front();
        if (norma(xy(final)-xy(primero))>.01 || std::abs(final.z-primero.z)>.01)
            throw std::invalid_argument("El ultimo punto debe repetir la posicion y elevacion de la meta.");
        auto n=coordenadas.size()-1;
        puntos.reserve(n+1);
        double acumulada=0;
        int sectorAnterior=1;
        for (size_t i=0;i<=n;++i)
        {
            auto p=i==n ? primero : coordenadas[i];
            if (i==n) p.sector=sectorAnterior;
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)
                || !std::isfinite(p.adherencia) || std::abs(p.x)>1e6 || std::abs(p.y)>1e6
                || std::abs(p.z)>1e4 || p.adherencia<.2 || p.adherencia>2
                || p.sector<sectorAnterior || p.sector>sectorAnterior+(i>0 ? 1 : 0) || p.sector>30)
                throw std::invalid_argument("Coordenadas, adherencia o secuencia de sectores fuera del dominio.");
            if (i!=0)
            {
                double d=norma(xy(p)-xy(puntos.back()));
                if (d<.05 || d>100 || std::abs(p.z-puntos.back().z)>d*.35)
                    throw std::invalid_argument("Hay puntos repetidos, saltos mayores de 100 m o rasantes mayores del 35 %.");
                acumulada+=d;
            }
            PuntoPista nodo;
            static_cast<CoordenadaPista&>(nodo)=p;
            nodo.s=acumulada;
            puntos.push_back(nodo);
            sectorAnterior=p.sector;
        }
        if (!std::isfinite(final.x) || !std::isfinite(final.y) || !std::isfinite(final.z)
            || acumulada<30 || acumulada>10000)
            throw std::invalid_argument("La longitud del circuito debe estar entre 30 y 10000 m.");
        for (size_t i=0;i<n;++i)
        {
            size_t anterior=(i+n-1)%n, siguiente=i+1;
            auto u=xy(puntos[i])-xy(puntos[anterior]);
            auto v=xy(puntos[siguiente])-xy(puntos[i]);
            double diagonal=norma(u+v);
            if (diagonal<.05 || punto(u,v)<-.5*norma(u)*norma(v))
                throw std::invalid_argument("Suaviza los vertices antes de importar la trayectoria.");
            puntos[i].curvatura=2*cruz(u,v)/(norma(u)*norma(v)*diagonal);
            puntos[i].pendiente=std::atan2(puntos[siguiente].z-puntos[anterior].z,norma(u)+norma(v));
            for (size_t j=i+2;j<n;++j)
                if ((i!=0 || j!=n-1) && interseca(xy(puntos[i]),xy(puntos[i+1]),xy(puntos[j]),xy(puntos[j+1])))
                    throw std::invalid_argument("La trayectoria plana tiene cruces o segmentos superpuestos.");
        }
        puntos.back().curvatura=puntos.front().curvatura;
        puntos.back().pendiente=puntos.front().pendiente;
    }

    PuntoPista Circuito::en(double s) const
    {
        if (s<=0) return puntos.front();
        if (s>=longitud()) return puntos.back();
        auto siguiente=std::upper_bound(puntos.begin(),puntos.end(),s,[](double valor,const PuntoPista& p){ return valor<p.s; });
        const auto& b=*siguiente;
        const auto& a=*(siguiente-1);
        double f=(s-a.s)/(b.s-a.s);
        auto mezclar=[&](double x,double y){ return x+f*(y-x); };
        PuntoPista p;
        p.s=s; p.x=mezclar(a.x,b.x); p.y=mezclar(a.y,b.y); p.z=mezclar(a.z,b.z);
        p.curvatura=mezclar(a.curvatura,b.curvatura); p.pendiente=mezclar(a.pendiente,b.pendiente);
        p.adherencia=a.adherencia; p.sector=a.sector;
        return p;
    }

    std::vector<PuntoPista> Circuito::discretizar(double paso) const
    {
        if (!std::isfinite(paso) || paso<.5 || paso>10)
            throw std::invalid_argument("El paso espacial debe estar entre 0.5 y 10 m.");
        std::vector<PuntoPista> malla{puntos.front()};
        double inicio=0;
        for (size_t i=1;i<puntos.size();++i)
        {
            if (puntos[i].sector==puntos[i-1].sector && i+1!=puntos.size()) continue;
            double fin=puntos[i].s;
            int n=static_cast<int>(std::ceil((fin-inicio)/paso));
            for (int j=1;j<n;++j) malla.push_back(en(inicio+(fin-inicio)*j/n));
            malla.push_back(puntos[i]);
            inicio=fin;
        }
        return malla;
    }
}
