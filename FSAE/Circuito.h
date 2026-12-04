#pragma once
#include "Simulacion.h"

namespace FSAE
{
    struct CoordenadaPista { double x, y, z = 0, adherencia = 1; int sector = 1; };
    struct PuntoPista : CoordenadaPista { double s = 0, curvatura = 0, pendiente = 0; };

    class Circuito
    {
        std::vector<PuntoPista> puntos;
    public:
        explicit Circuito(const std::vector<CoordenadaPista>& coordenadas);
        double longitud() const { return puntos.back().s; }
        const std::vector<PuntoPista>& trayectoria() const { return puntos; }
        std::vector<PuntoPista> discretizar(double paso) const;
        PuntoPista en(double s) const;
    };

    struct OpcionesVuelta
    {
        double paso = 2;
        bool lanzada = true;
        double potencia = 1;
    };

    class SimuladorVuelta
    {
    public:
        Resultado ejecutar(const MonoplazaFSAE&, const Condicion&, const Circuito&, const OpcionesVuelta&) const;
    };
}
