#pragma once
#include "Vehiculo.h"

namespace FSAE
{
    struct Condicion { double densidad, pendiente, viento, adherencia; };
    struct Ensayo { double distancia, radio, velocidadInicial, paso; };

    struct Muestra
    {
        double tiempo = 0, distancia = 0, velocidad = 0, ax = 0, ay = 0;
        double rpmICE = 0, rpmEV = 0;
        int marcha = 0;
        double torqueICE = 0, torqueEV = 0, potenciaICE = 0, potenciaEV = 0;
        double traccion = 0, arrastre = 0, rodadura = 0, aero = 0, frente = 0, atras = 0;
        double voltaje = 0, corriente = 0, soc = 0, combustible = 0, bateriaJ = 0;
        double x = 0, y = 0, z = 0, curvatura = 0, acelerador = 0, freno = 0;
        int sector = 0;
    };

    class Telemetria
    {
        std::vector<Muestra> datos;
    public:
        void registrar(const Muestra& muestra) { datos.push_back(muestra); }
        const std::vector<Muestra>& muestras() const { return datos; }
    };

    struct Resultado
    {
        Telemetria telemetria;
        double vmax = 0, ax = 0, ay = 0, potencia = 0;
        double techoAsistenciaVuelta = 1;
        void registrar(const Muestra& muestra);
        const Muestra& final() const { return telemetria.muestras().back(); }
    };

    class PruebaFSAE
    {
    public:
        virtual ~PruebaFSAE() = default;
        virtual Resultado ejecutar(const MonoplazaFSAE&, const Condicion&, const Ensayo&) const = 0;
    };

    class PruebaLongitudinal : public PruebaFSAE
    {
    protected:
        Resultado integrar(const MonoplazaFSAE&, const Condicion&, const Ensayo&, bool frenando) const;
    };

    class PruebaLateral : public PruebaFSAE
    {
    protected:
        double margen(const MonoplazaFSAE&, const Condicion&, double radio, double velocidad) const;
    };

    class PruebaAceleracion : public PruebaLongitudinal
    {
    public:
        Resultado ejecutar(const MonoplazaFSAE& v, const Condicion& c, const Ensayo& e) const override
        { return integrar(v, c, e, false); }
    };

    class PruebaFrenado : public PruebaLongitudinal
    {
    public:
        Resultado ejecutar(const MonoplazaFSAE& v, const Condicion& c, const Ensayo& e) const override
        { return integrar(v, c, e, true); }
    };

    class PruebaSkidpad : public PruebaLateral
    {
    public:
        Resultado ejecutar(const MonoplazaFSAE&, const Condicion&, const Ensayo&) const override;
    };
}
