#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace FSAE
{
    inline constexpr double g = 9.80665;
    inline constexpr double pi = 3.141592653589793;
    inline constexpr double rpmARad = 2 * pi / 60;
    inline constexpr double joulesPorKWh = 3600000;

    struct Chasis
    {
        double ejes, altura, reparto;
        enum Traccion { FWD, RWD, AWD } traccion;
        double cargaDelantera(double masa, double pendiente, double acel,
            double aero, double balance) const
        {
            double peso = masa * g * std::cos(pendiente);
            double transferencia = masa * (acel + g * std::sin(pendiente)) * altura / ejes;
            return std::clamp(peso * reparto + aero * balance - transferencia, 0.0, peso + aero);
        }
        double cargaMotriz(double delantera, double total) const
        {
            if (traccion == FWD) return delantera;
            if (traccion == RWD) return total - delantera;
            return total;
        }
    };

    struct Aerodinamica
    {
        double area, cd, cl, balance;
        double presion(double densidad, double aire) const { return 0.5 * densidad * area * aire * aire; }
        double arrastre(double densidad, double aire) const { return std::copysign(cd * presion(densidad, aire), aire); }
        double carga(double densidad, double aire) const { return cl * presion(densidad, aire); }
    };

    struct Neumaticos
    {
        double radio, muX, muY, crr;
        double limiteLongitudinal(double normal, double factor) const { return normal * muX * factor; }
    };

    struct Frenos
    {
        double torque, reparto;
        double fuerza(double radio, double limite, double frente) const
        {
            double pedido = torque / radio;
            return std::min(pedido * reparto, limite * frente)
                + std::min(pedido * (1 - reparto), limite * (1 - frente));
        }
    };

    struct Transmision
    {
        double final, eficiencia, rpmCambio, pausa;
        std::vector<double> marchas;
        double relacion(size_t marcha) const { return final * marchas.at(marcha); }
    };

    struct PuntoCurva { double rpm, torque; };

    class Motor
    {
        double potencia, minima, maxima;
        std::vector<PuntoCurva> curva;
    protected:
        Motor() : potencia(0), minima(0), maxima(0) {}
        Motor(double w, double desde, double hasta, const std::vector<PuntoCurva>& puntos)
            : potencia(w), minima(desde), maxima(hasta), curva(puntos)
        {
            if (!std::isfinite(w) || !std::isfinite(desde) || !std::isfinite(hasta) ||
                w <= 0 || desde < 0 || hasta <= desde || puntos.size() < 2
                || puntos.front().rpm > desde || puntos.back().rpm < hasta)
                throw std::invalid_argument("Curva o limites de motor incompletos");
            for (size_t i = 0; i < puntos.size(); ++i)
                if (!std::isfinite(puntos[i].rpm) || !std::isfinite(puntos[i].torque) || puntos[i].torque < 0
                    || (i && puntos[i - 1].rpm >= puntos[i].rpm))
                    throw std::invalid_argument("Curva de motor invalida");
        }
    public:
        double potenciaNominal() const { return potencia; }
        double rpmMinima() const { return minima; }
        double rpmMaxima() const { return maxima; }
        double torque(double rpm) const
        {
            if (curva.empty() || !std::isfinite(rpm) || rpm < minima || rpm > maxima) return 0;
            auto siguiente = std::lower_bound(curva.begin(), curva.end(), rpm,
                [](const PuntoCurva& p, double valor) { return p.rpm < valor; });
            if (siguiente == curva.begin() || siguiente->rpm == rpm) return siguiente->torque;
            const auto& anterior = *(siguiente - 1);
            return anterior.torque + (siguiente->torque - anterior.torque)
                * (rpm - anterior.rpm) / (siguiente->rpm - anterior.rpm);
        }
        double torqueDisponible(double rpm, double limiteW) const
        {
            double disponible = torque(rpm);
            return rpm > 0 ? std::min(disponible, std::min(potencia, limiteW) / (rpm * rpmARad)) : disponible;
        }
    };

    struct MotorCombustion : Motor
    {
        double eficiencia = 1;
        MotorCombustion() = default;
        MotorCombustion(double w, double desde, double hasta, const std::vector<PuntoCurva>& puntos, double eta)
            : Motor(w, desde, hasta, puntos), eficiencia(eta) {}
    };

    struct MotorElectrico : Motor
    {
        double corriente = 0, eficiencia = 1, regeneracion = 0, reduccion = 1;
        MotorElectrico() = default;
        MotorElectrico(double w, double desde, double hasta, const std::vector<PuntoCurva>& puntos,
            double amperios, double eta, double regenerativa, double relacion)
            : Motor(w, desde, hasta, puntos), corriente(amperios), eficiencia(eta),
              regeneracion(regenerativa), reduccion(relacion) {}
    };

    struct Bateria
    {
        double voltaje, ah, resistencia, descarga, carga, inicial, minimo, maximo;
        double capacidad() const { return voltaje * ah * 3600; }
        double terminal(double amperios) const { return voltaje - resistencia * amperios; }
        double limiteDescarga(double soc, double reserva, double motorA, double dt) const
        {
            double energia = std::max(0.0, soc - std::max(minimo, reserva)) * capacidad();
            double limite = std::min({ descarga, motorA, energia / (voltaje * dt) });
            return resistencia > 0 ? std::min(limite, voltaje / (2 * resistencia)) : limite;
        }
        double corrienteParaPotencia(double potencia) const
        {
            if (potencia == 0) return 0;
            // Raíz de menor magnitud, estable también cuando R es cero.
            return 2 * potencia / (voltaje + std::sqrt(std::max(0.0, voltaje * voltaje - 4 * resistencia * potencia)));
        }
    };

    struct DepositoCombustible
    {
        double inicial, pci;
        double energiaDisponible(double consumido) const { return std::max(0.0, inicial - consumido) * pci; }
    };

    struct GestorEnergia
    {
        double fraccionElectrica, reserva;
        bool regeneracion;
        double asignarElectrico(double objetivo, double termico, double electrico) const
        {
            return std::min(std::min(objetivo, electrico),
                std::max(objetivo * fraccionElectrica, objetivo - termico));
        }
    };

    struct Componentes
    {
        Chasis chasis{};
        Aerodinamica aero{};
        Neumaticos neumaticos{};
        Frenos frenos{};
        Transmision caja{};
        Bateria bateria{};
        DepositoCombustible deposito{};
        GestorEnergia energia{};
    };
}

