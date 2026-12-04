#pragma once
#include <string>
#include "Componentes.h"

namespace FSAE
{
    class Vehiculo
    {
        std::string nombre;
        double masaVehiculo;
    protected:
        Vehiculo(const std::string& nombre, double masa) { setNombre(nombre); setMasaVehiculo(masa); }
    public:
        virtual ~Vehiculo() = default;
        void setNombre(const std::string& valor)
        {
            if (valor.empty()) throw std::invalid_argument("Nombre vacio");
            nombre = valor;
        }
        void setMasaVehiculo(double valor)
        {
            if (!std::isfinite(valor) || valor <= 0) throw std::invalid_argument("Masa invalida");
            masaVehiculo = valor;
        }
        const std::string& getNombre() const { return nombre; }
        double getMasaVehiculo() const { return masaVehiculo; }
        virtual std::string getTipo() const = 0;
        virtual double getMasaTotal() const = 0;
    };

    class MonoplazaFSAE : public Vehiculo
    {
        int idConfiguracion;
        double masaPiloto;
        Componentes componentes;
    protected:
        MonoplazaFSAE(int id, const std::string& nombre, double masa, double piloto, const Componentes& piezas)
            : Vehiculo(nombre, masa), componentes(piezas)
        {
            setIdConfiguracion(id);
            setMasaPiloto(piloto);
        }
    public:
        void setIdConfiguracion(int valor)
        {
            if (valor < 0) throw std::invalid_argument("ID invalido");
            idConfiguracion = valor;
        }
        void setMasaPiloto(double valor)
        {
            if (!std::isfinite(valor) || valor <= 0) throw std::invalid_argument("Masa de piloto invalida");
            masaPiloto = valor;
        }
        int getIdConfiguracion() const { return idConfiguracion; }
        double getMasaPiloto() const { return masaPiloto; }
        double getMasaTotal() const override { return getMasaVehiculo() + masaPiloto; }
        const Componentes& getComponentes() const { return componentes; }
        virtual const MotorCombustion* combustion() const { return nullptr; }
        virtual const MotorElectrico* electrico() const { return nullptr; }
        double getPotenciaInstalada() const
        {
            return ((combustion() ? combustion()->potenciaNominal() : 0)
                + (electrico() ? electrico()->potenciaNominal() : 0)) / 1000;
        }
        double calcularPotenciaMasa() const { return getPotenciaInstalada() * 1000 / getMasaTotal(); }
    };

    class MonoplazaICE : public MonoplazaFSAE
    {
        MotorCombustion motor;
    public:
        MonoplazaICE(const std::string& nombre, double masa, double piloto, const Componentes& piezas, const MotorCombustion& motor)
            : MonoplazaICE(0, nombre, masa, piloto, piezas, motor) {}
        MonoplazaICE(int id, const std::string& nombre, double masa, double piloto, const Componentes& piezas, const MotorCombustion& motor)
            : MonoplazaFSAE(id, nombre, masa, piloto, piezas), motor(motor) {}
        std::string getTipo() const override { return "ICE"; }
        const MotorCombustion* combustion() const override { return &motor; }
    };

    class MonoplazaEV : public MonoplazaFSAE
    {
        MotorElectrico motor;
    public:
        MonoplazaEV(const std::string& nombre, double masa, double piloto, const Componentes& piezas, const MotorElectrico& motor)
            : MonoplazaEV(0, nombre, masa, piloto, piezas, motor) {}
        MonoplazaEV(int id, const std::string& nombre, double masa, double piloto, const Componentes& piezas, const MotorElectrico& motor)
            : MonoplazaFSAE(id, nombre, masa, piloto, piezas), motor(motor) {}
        std::string getTipo() const override { return "EV"; }
        const MotorElectrico* electrico() const override { return &motor; }
    };

    class MonoplazaHEV : public MonoplazaFSAE
    {
        MotorCombustion termico;
        MotorElectrico motor;
    public:
        MonoplazaHEV(const std::string& nombre, double masa, double piloto, const Componentes& piezas,
            const MotorCombustion& termico, const MotorElectrico& motor)
            : MonoplazaHEV(0, nombre, masa, piloto, piezas, termico, motor) {}
        MonoplazaHEV(int id, const std::string& nombre, double masa, double piloto, const Componentes& piezas,
            const MotorCombustion& termico, const MotorElectrico& motor)
            : MonoplazaFSAE(id, nombre, masa, piloto, piezas), termico(termico), motor(motor) {}
        std::string getTipo() const override { return "HEV"; }
        const MotorCombustion* combustion() const override { return &termico; }
        const MotorElectrico* electrico() const override { return &motor; }
    };
}
