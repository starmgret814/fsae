#pragma once
#include "Grafico.h"
#include "TablaApex.h"
#include "VistaCircuito.h"

namespace FSAE
{
    ref class TrabajoSimulacion
    {
    internal:
        Repositorio^ datos;
        int configuracion, prueba, condicion, parametro;
        double paso, inicio, porcentaje;
        double temperatura, densidad, pendiente, viento, adherencia;
        int ultima;
        int completadas;
        Exception^ error;
    };

    public ref class MainForm : public Form
    {
    private:
        Repositorio^ datos;
        DataTable^ configuraciones;
        DataTable^ pruebas;
        DataTable^ condiciones;
        TableLayoutPanel^ marco;
        FlowLayoutPanel^ menu;
        FlowLayoutPanel^ filtros;
        Panel^ cuerpo;
        Label^ titulo;
        Label^ detalle;
        Label^ estado;
        Label^ nota;
        Grafico^ grafico;
        Grafico^ graficoSecundario;
        TablaApex^ tabla;
        TablaApex^ tablaAuxiliar;
        TableLayoutPanel^ resumen;
        TableLayoutPanel^ resultadoSimulador;
        DataTable^ curvasGuardadas;
        DataSet^ detallesTecnicos;
        ComboBox^ cboSubsistema;
        ComboBox^ cboReferencia;
        String^ versionMySQL;
        float escala;
        ComboBox^ cboConfig;
        ComboBox^ cboPrueba;
        ComboBox^ cboCondicion;
        ComboBox^ cboTipo;
        ComboBox^ cboVariable;
        ComboBox^ cboParametro;
        NumericUpDown^ numPaso;
        NumericUpDown^ numInicio;
        NumericUpDown^ numPorcentaje;
        NumericUpDown^ numTemperatura;
        NumericUpDown^ numDensidad;
        NumericUpDown^ numPendiente;
        NumericUpDown^ numViento;
        NumericUpDown^ numAdherencia;
        NumericUpDown^ numPuerto;
        TextBox^ txtUsuario;
        TextBox^ txtClave;
        bool simulando;
        int pagina;
        int simulacionActual;
        int vueltaActual;
        int referencia;
        int referenciaEstudio;
        int filtroPrueba;
        int filtroCondicion;
        int filtroConfiguracion;
        int filtroTipo;
        DataTable^ muestras;
        DataRow^ corrida;
        bool preparandoVista;


        Button^ Accion(String^ texto, EventHandler^ evento);
        Label^ Texto(String^ texto);
        ComboBox^ Lista(String^ etiqueta, DataTable^ fuente, bool todos);
        ComboBox^ Opciones(String^ etiqueta, array<String^>^ valores);
        NumericUpDown^ Numero(String^ etiqueta, double min, double max, double inicial, int decimales, double paso);
        TablaApex^ Cuadricula();
        void PedirActualizar(Object^, EventArgs^);
        void Navegar(Object^, EventArgs^);
        void Abrir(int indice);
        void Conectar(Object^, EventArgs^);
        void Actualizar();
        void Error(Exception^ ex);
        void TablaDatos(DataTable^ fuente, String^ columnas);
        void VincularTabla(TablaApex^ destino, DataTable^ fuente, String^ columnas);
        void PrepararContenido();
        void CrearFiltros();
        Control^ Seccion(String^ nombre, Control^ contenido, Button^ accion);
        void AjustarGraficos(Object^, EventArgs^);
        void Indicadores(array<String^>^ etiquetas, array<String^>^ valores, array<Color>^ colores);
        void MostrarBaseDatos(Object^, EventArgs^);
        void MostrarSubsistema(Object^, EventArgs^);
        void CambiarEntradas(Object^, EventArgs^);
        void CargarAmbiente(Object^, EventArgs^);
        void MostrarResultadoSimulador(Object^, EventArgs^);
        void AjustarResultadoSimulador(Object^, EventArgs^);
        void ReiniciarGrafico(Object^, EventArgs^);
        void CompararCurvas(Object^, EventArgs^);
        void MostrarSensibilidad(DataTable^ ranking);
        void Curvas();
        void Telemetria();
        void GraficoActual(Object^, EventArgs^);
        void MostrarRanking(DataTable^ ranking);
        void AbrirCorrida(Object^, EventArgs^);
        void DobleClic(Object^, DataGridViewCellEventArgs^);
        void UsarCorrida(Object^, EventArgs^);
        void SeleccionarReferencia(Object^, EventArgs^);
        void VerEntradas(Object^, EventArgs^);
        void RestablecerComparacion(Object^, EventArgs^);
        void Ejecutar(Object^, EventArgs^);
        void Trabajo(Object^);
        void Terminar(TrabajoSimulacion^);
        void CambiarPrueba(Object^, EventArgs^);
        void AjustarAncho(Object^, EventArgs^);
        int Clave(ComboBox^ combo);

    public:
        MainForm();
    };
}





