#pragma once
#using <System.Xml.dll>
#include "ConexionMySQL.h"
#include "Simulacion.h"
#include "Circuito.h"

using namespace System::Data;
using namespace System::Collections::Generic;

namespace FSAE
{
    ref class Repositorio
    {
        ConexionMySQL^ origen;
        static double D(DataRow^ fila, String^ campo);
        static DataRow^ Unica(DataTable^ tabla);
        static String^ Json(DataTable^ tabla);
        static String^ Huella(String^ texto);
        static DataTable^ Leer(MySqlConnection^ cn, MySqlTransaction^ tx, String^ sql,
            array<String^>^ nombres, array<Object^>^ valores);
        static MySqlCommand^ Comando(MySqlConnection^ cn, MySqlTransaction^ tx,
            String^ sql, array<String^>^ nombres, array<Object^>^ valores);
        bool TieneTrazabilidad(MySqlConnection^ cn);
        void ExigirTrazabilidad(MySqlConnection^ cn);
        static void Agregar(MySqlCommand^ cmd, String^ nombre, Object^ valor);
        static bool TieneCircuitos(MySqlConnection^ cn);
        static void Insertar(MySqlConnection^ cn, MySqlTransaction^ tx, String^ sql,
            array<String^>^ nombres, array<Object^>^ valores);
        static void GuardarTelemetriaVuelta(MySqlConnection^ cn, MySqlTransaction^ tx,
            int simulacion, const Resultado& resultado, bool termico, double pci);
        int GuardarCircuito(String^ nombre, String^ origenDato, const Circuito& circuito);
        int EjecutarInterno(int configuracion, int prueba, int condicion, double paso, double velocidadKmh,
            int parametro, double factor, int idCircuito, bool lanzada, bool ajustarAmbiente,
            double temperatura, double densidad, double pendienteGrados, double viento, double adherencia);
    internal:
        Repositorio(ConexionMySQL^ db) : origen(db) {}
        bool TieneTrazabilidad();
        DataTable^ Configuraciones();
        DataTable^ Pruebas();
        DataTable^ Condiciones();
        DataTable^ Curvas(int id);
        DataTable^ Ficha(int id);
        DataSet^ DetalleTecnico(int id);
        DataTable^ Conteos();
        DataTable^ CorridasComparables(int prueba, int condicion, int configuracion, String^ tipo, int referencia);
        DataTable^ Historial(int configuracion, int prueba, int condicion, String^ tipo);
        DataTable^ TelemetriaGuardada(int id);
        DataTable^ Estadisticas(int prueba, int condicion, int configuracion, String^ tipo, int referencia);
        String^ Entradas(int id);
        bool TieneCircuitos();
        int CrearCircuitoIncluido(String^ nombre);
        int ImportarCircuito(String^ ruta);
        DataTable^ Circuitos();
        DataTable^ Trayectoria(int id);
        DataTable^ Vueltas(int circuito);
        DataTable^ MuestrasVuelta(int simulacion);
        DataTable^ TiemposSector(int simulacion);
        DataTable^ ComparablesVuelta(int simulacion);
        int EjecutarVuelta(int configuracion, int circuito, int condicion, double paso, bool lanzada,
            int parametro, double factor);
        int EjecutarVueltaAjustada(int configuracion, int circuito, int condicion, double paso, bool lanzada,
            int parametro, double factor, double temperatura, double densidad, double pendienteGrados,
            double viento, double adherencia);
        int Ejecutar(int configuracion, int prueba, int condicion, double paso, double velocidadKmh,
            int parametro, double factor);
        int EjecutarAjustado(int configuracion, int prueba, int condicion, double paso, double velocidadKmh,
            int parametro, double factor, double temperatura, double densidad, double pendienteGrados,
            double viento, double adherencia);
    };
}

