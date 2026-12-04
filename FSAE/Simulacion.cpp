#include "Simulacion.h"

namespace FSAE
{
    void Resultado::registrar(const Muestra& m)
    {
        telemetria.registrar(m);
        vmax = std::max(vmax, m.velocidad);
        if (std::abs(m.ax) > std::abs(ax)) ax = m.ax;
        ay = std::max(ay, std::abs(m.ay));
        potencia = std::max(potencia, m.potenciaICE + m.potenciaEV);
    }

    static void Cargas(Muestra& m, const Componentes& p, const Condicion& c, double masa, double aceleracion)
    {
        double aire = m.velocidad + c.viento;
        m.aero = p.aero.carga(c.densidad, aire);
        m.arrastre = p.aero.arrastre(c.densidad, aire);
        double normal = masa * g * std::cos(c.pendiente) + m.aero;
        m.rodadura = p.neumaticos.crr * normal;
        m.frente = p.chasis.cargaDelantera(masa, c.pendiente, aceleracion, m.aero, p.aero.balance);
        m.atras = normal - m.frente;
    }

    Resultado PruebaLongitudinal::integrar(const MonoplazaFSAE& v, const Condicion& c,
        const Ensayo& e, bool frenando) const
    {
        if (e.paso < 0.001 || e.paso > 0.1 || e.velocidadInicial < 0
            || (frenando ? e.velocidadInicial <= 0 : e.distancia <= 0))
            throw std::invalid_argument("Parametros de prueba longitudinal invalidos");
        const auto& p = v.getComponentes();
        auto ice = v.combustion();
        auto ev = v.electrico();
        const double radio = p.neumaticos.radio;
        const double eta = p.caja.eficiencia;
        size_t marcha = 0;
        double pausa = 0;
        Muestra m;
        m.velocidad = e.velocidadInicial;
        m.soc = ev ? p.bateria.inicial : 0;
        m.voltaje = ev ? p.bateria.voltaje : 0;
        const double pendiente = g * std::sin(c.pendiente);
        Cargas(m, p, c, v.getMasaTotal(), 0);
        Resultado r;
        r.registrar(m);
        while (m.tiempo < 180)
        {
            double dt = e.paso;
            double masa = v.getMasaTotal() - m.combustible;
            double rueda = m.velocidad / radio;
            double relacionICE = ice ? p.caja.relacion(marcha) : 1;
            if (!frenando && ice && pausa <= 0 && marcha + 1 < p.caja.marchas.size()
                && rueda * relacionICE / rpmARad >= p.caja.rpmCambio)
            {
                ++marcha;
                pausa = p.caja.pausa;
                relacionICE = p.caja.relacion(marcha);
            }
            if (pausa > 0) dt = std::min(dt, pausa);
            m.marcha = !frenando && ice ? static_cast<int>(marcha + 1) : 0;
            m.rpmICE = !frenando && ice ? std::max(ice->rpmMinima(), rueda * relacionICE / rpmARad) : 0;
            m.rpmEV = ev ? rueda * ev->reduccion / rpmARad : 0;

            double motorICE = 0;
            if (ice && !frenando && pausa <= 0)
            {
                double limite = p.deposito.energiaDisponible(m.combustible) * ice->eficiencia / dt;
                motorICE = ice->torqueDisponible(m.rpmICE, limite) * relacionICE * eta / radio;
            }

            double motorEV = 0;
            if (ev && !frenando)
            {
                double corriente = p.bateria.limiteDescarga(m.soc, p.energia.reserva, ev->corriente, dt);
                if (corriente > 0)
                {
                    double limite = corriente * p.bateria.terminal(corriente) * ev->eficiencia;
                    motorEV = ev->torqueDisponible(m.rpmEV, limite) * ev->reduccion * eta / radio;
                }
            }

            auto fuerza = [&](double ax)
            {
                Cargas(m, p, c, masa, ax);
                double total = m.frente + m.atras;
                if (frenando)
                    return -p.frenos.fuerza(radio, p.neumaticos.limiteLongitudinal(total, c.adherencia), m.frente / total);
                double normal = p.chasis.cargaMotriz(m.frente, total);
                return std::min(motorICE + motorEV, p.neumaticos.limiteLongitudinal(normal, c.adherencia));
            };

            // Resuelve el acoplamiento entre la fuerza de neumáticos y la transferencia.
            fuerza(0);
            double libre = -(m.arrastre + m.rodadura) / masa - pendiente;
            double rango = p.neumaticos.limiteLongitudinal(m.frente + m.atras, c.adherencia) / masa;
            double inferior = libre - rango, superior = libre + rango;
            for (int i = 0; i < 32; ++i)
            {
                double medio = (inferior + superior) / 2;
                if (libre + fuerza(medio) / masa > medio) inferior = medio;
                else superior = medio;
            }
            m.ax = (inferior + superior) / 2;
            m.traccion = fuerza(m.ax);
            if (!frenando && m.velocidad == 0 && m.ax <= 0)
                throw std::runtime_error("La fuerza disponible no permite iniciar la prueba");
            if (frenando && m.ax >= 0)
                throw std::runtime_error("Los frenos no consiguen desacelerar en estas condiciones");

            double fuerzaEV = 0, fuerzaICE = 0;
            if (!frenando)
            {
                fuerzaEV = p.energia.asignarElectrico(m.traccion, motorICE, motorEV);
                fuerzaICE = m.traccion - fuerzaEV;
            }
            else if (ev && p.energia.regeneracion && m.velocidad > 0 && m.rpmEV <= ev->rpmMaxima())
            {
                double margenCarga = std::max(0.0, p.bateria.maximo - m.soc) * p.bateria.capacidad();
                double carga = std::min({ p.bateria.carga, ev->corriente, margenCarga / (dt * p.bateria.voltaje) });
                double maximoW = std::min(ev->regeneracion, carga * p.bateria.terminal(-carga) / ev->eficiencia);
                double frente = m.frente / (m.frente + m.atras);
                double limiteFrente = p.neumaticos.limiteLongitudinal(m.frente, c.adherencia);
                double limiteAtras = p.neumaticos.limiteLongitudinal(m.atras, c.adherencia);
                double frenoFrente = std::min(p.frenos.torque / radio * p.frenos.reparto, limiteFrente);
                double frenoAtras = std::min(p.frenos.torque / radio * (1 - p.frenos.reparto), limiteAtras);
                double motriz = p.chasis.cargaMotriz(frenoFrente, frenoFrente + frenoAtras);
                fuerzaEV = -std::min({ -m.traccion, motriz, maximoW / (m.velocidad * eta),
                    ev->torque(m.rpmEV) * ev->reduccion / (radio * eta) });
            }

            // Corta el último intervalo en el evento físico, usando aceleración constante durante el paso.
            bool fin = false;
            if (m.ax < 0 && m.velocidad + m.ax * dt <= 0)
            {
                dt = m.velocidad / -m.ax;
                fin = frenando;
            }
            double avance = (m.velocidad + 0.5 * m.ax * dt) * dt;
            if (!frenando && m.distancia + avance >= e.distancia)
            {
                double resto = e.distancia - m.distancia;
                double vf = std::sqrt(std::max(0.0, m.velocidad * m.velocidad + 2 * m.ax * resto));
                dt = 2 * resto / (m.velocidad + vf);
                avance = resto;
                fin = true;
            }
            m.torqueICE = fuerzaICE * radio / (relacionICE * eta);
            m.potenciaICE = m.torqueICE * m.rpmICE * rpmARad;
            m.torqueEV = ev ? fuerzaEV * radio * (frenando ? eta : 1 / eta) / ev->reduccion : 0;
            m.potenciaEV = m.torqueEV * m.rpmEV * rpmARad;
            if (ice) m.combustible += m.potenciaICE * dt / (ice->eficiencia * p.deposito.pci);
            if (ev)
            {
                double terminalW = m.potenciaEV >= 0 ? m.potenciaEV / ev->eficiencia : m.potenciaEV * ev->eficiencia;
                m.corriente = p.bateria.corrienteParaPotencia(terminalW);
                m.voltaje = p.bateria.terminal(m.corriente);
                m.bateriaJ += p.bateria.voltaje * m.corriente * dt;
                m.soc = p.bateria.inicial - m.bateriaJ / p.bateria.capacidad();
            }

            m.tiempo += dt;
            m.distancia += avance;
            m.velocidad = frenando && fin ? 0 : std::max(0.0, m.velocidad + m.ax * dt);
            pausa = pausa - dt > 1e-12 ? pausa - dt : 0;
            r.registrar(m);
            if (fin) return r;
        }
        throw std::runtime_error("No se alcanzo el objetivo dentro de 180 s");
    }

    double PruebaLateral::margen(const MonoplazaFSAE& v, const Condicion& c, double radio, double velocidad) const
    {
        const auto& p = v.getComponentes();
        double carga = v.getMasaTotal() * g + p.aero.carga(c.densidad, velocidad + c.viento);
        return p.neumaticos.muY * c.adherencia * carga - v.getMasaTotal() * velocidad * velocidad / radio;
    }

    Resultado PruebaSkidpad::ejecutar(const MonoplazaFSAE& v, const Condicion& c, const Ensayo& e) const
    {
        if (e.radio <= 0 || e.paso < 0.001 || e.paso > 0.1 || std::abs(c.pendiente) > 1e-9)
            throw std::invalid_argument("Skidpad requiere radio positivo y superficie horizontal");
        double inferior = 0, superior = 1;
        while (superior < 128 && margen(v, c, e.radio, superior) > 0) superior *= 2;
        if (margen(v, c, e.radio, superior) > 0)
            throw std::runtime_error("El modelo lateral no encuentra un limite finito en su dominio");
        for (int i = 0; i < 40; ++i)
        {
            double medio = (inferior + superior) / 2;
            if (margen(v, c, e.radio, medio) >= 0) inferior = medio;
            else superior = medio;
        }
        double longitud = 2 * pi * e.radio;
        double vuelta = longitud / inferior;
        if (vuelta > 180) throw std::runtime_error("Vuelta fuera del dominio temporal");
        Muestra m;
        m.velocidad = inferior;
        m.ay = inferior * inferior / e.radio;
        Cargas(m, v.getComponentes(), c, v.getMasaTotal(), 0);
        Resultado r;
        for (double t = 0; t < vuelta; t += e.paso)
        {
            m.tiempo = t;
            m.distancia = inferior * t;
            r.registrar(m);
        }
        m.tiempo = vuelta;
        m.distancia = longitud;
        r.registrar(m);
        return r;
    }
}


