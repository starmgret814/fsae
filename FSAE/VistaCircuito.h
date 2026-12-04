#pragma once
#include "MapaCircuito.h"
#include "TablaApex.h"

namespace FSAE
{
    ref class SolicitudVuelta
    {
    internal:
        int config, circuito, condicion, parametro, id;
        double paso, factor, temperatura, densidad, pendiente, viento, adherencia;
        bool lanzada;
        Exception^ error;
    };

    ref class VistaCircuito : UserControl
    {
        Repositorio^ datos;
        float escala;
        Label^ estado;
        Label^ resumen;
        FlowLayoutPanel^ entrada;
        FlowLayoutPanel^ analisis;
        SelectorApex ^circuitos,^config,^ambiente,^salida,^parametro,^vueltas,^referencia,^eje,^canal,^ritmo;
        CampoNumero ^paso,^factor;
        CampoNumero ^temperatura,^densidad,^pendiente,^viento,^adherencia;
        BotonApex^ reproducir;
        MapaCircuito^ mapa;
        Grafico ^perfil,^delta;
        TablaApex^ sectores;
        DataTable ^geometria,^actual,^listaVueltas;
        Dictionary<int,DataTable^>^ cache;
        CursorGrafico^ cursor;
        Timer^ reloj;
        ToolTip^ ayuda;
        System::Diagnostics::Stopwatch^ tiempoReal;
        double segundo;
        int idVuelta;
        bool preparando, reproduciendo, ocupado;
        Color tono;

        Label^ Rotulo(String^ texto);
        FlowLayoutPanel^ Campo(FlowLayoutPanel^ fila,String^ etiqueta);
        SelectorApex^ Elegir(FlowLayoutPanel^ fila,String^ etiqueta,int ancho,array<String^>^ opciones);
        CampoNumero^ Numero(FlowLayoutPanel^ fila,String^ etiqueta,int ancho,double inferior,double superior,double inicial);
        BotonApex^ Accion(FlowLayoutPanel^ fila,String^ texto,EventHandler^ accion,bool principal);
        void MostrarError(Exception^ error);
        void CargarCircuitos(int preferido,int vuelta);
        void CambiarCircuito(Object^,EventArgs^);
        void CargarAmbiente(Object^,EventArgs^);
        void ListarVueltas(int preferida);
        void CambiarVuelta(Object^,EventArgs^);
        void CambiarGrafico(Object^,EventArgs^);
        void CargarCanales();
        void DibujarSeries();
        void CursorMovido(Object^,EventArgs^);
        void AplicarSegundo(double valor);
        void Alternar(Object^,EventArgs^);
        void Inicio(Object^,EventArgs^);
        void Avanzar(Object^,EventArgs^);
        void Pausar();
        void Importar(Object^,EventArgs^);
        void Simular(Object^,EventArgs^);
        void Calcular(Object^ solicitud);
        void Terminar(SolicitudVuelta^ solicitud);
        void SectorTabla(DataTable^ tiempos);
        int Id(SelectorApex^ selector);

    internal:
        VistaCircuito(Repositorio^ origen,float dpi,int preferida);
        ~VistaCircuito();
    };
}
