#include "../FSAE/MainForm.h"
#include <memory>

using namespace FSAE;
using namespace System::IO;
using namespace System::Threading;
using namespace System::Drawing::Imaging;
using namespace System::Runtime::InteropServices;

ref class EscalaWindows abstract sealed
{
internal:
    [DllImport("user32.dll")]
    static IntPtr SetThreadDpiAwarenessContext(IntPtr contexto);
};

static void Comprobar(bool valido, String^ mensaje)
{
    if (!valido) throw gcnew InvalidOperationException(mensaje);
}

static double D(DataRow^ fila, String^ nombre) { return Convert::ToDouble(fila[nombre]); }

static void VerificarVueltas(Repositorio^ datos,ConexionMySQL^ conexion,StreamWriter^ log,String^ carpeta)
{
    const int circuito=datos->CrearCircuitoIncluido(L"Mónaco");
    auto pista=datos->Trayectoria(circuito);
    Comprobar(pista->Rows->Count>100 && D(pista->Rows[0],"x_m")==D(pista->Rows[pista->Rows->Count-1],"x_m"),"Geometría cerrada");
    Comprobar(Math::Abs(D(pista->Rows[pista->Rows->Count-1],"distancia_m")-3337)<.01,
        "Longitud del circuito Mónaco");
    double tiempos[3]{};
    int vueltaBase=0;
    for (int config=1;config<=3;++config)
    {
        const int id=datos->EjecutarVuelta(config,circuito,1,2,true,0,1);
        if (config==3) vueltaBase=id;
        auto telem=datos->MuestrasVuelta(id);
        auto primero=telem->Rows[0], fin=telem->Rows[telem->Rows->Count-1];
        double anteriorS=-1, anteriorT=-1, bateriaAnterior=0, combustibleAnterior=0;
        double anteriorV=D(primero,"velocidad_m_s");
        bool regenero=false;
        auto ficha=datos->Ficha(config)->Rows[0];
        double masaBase=D(ficha,"masa_vehiculo_kg")+D(ficha,"masa_piloto_kg");
        double muX=D(ficha,"adherencia_longitudinal"), muY=D(ficha,"adherencia_lateral");
        for each(DataRow^ fila in telem->Rows)
        {
            double s=D(fila,"distancia_m"), t=D(fila,"tiempo_s"), v=D(fila,"velocidad_m_s");
            Comprobar(s>anteriorS && t>anteriorT && v>0,"Progresión de la vuelta lanzada");
            double pedal=D(fila,"acelerador_pct"), freno=D(fila,"freno_pct");
            Comprobar(pedal>=0 && pedal<=100 && freno>=0 && freno<=100 && pedal*freno==0,"Demanda de pedales");
            double normal=D(fila,"carga_delantera_n")+D(fila,"carga_trasera_n");
            Comprobar(Math::Abs(D(fila,"fuerza_traccion_n"))<=normal*1.45+.02,"Adherencia longitudinal disponible");
            if (anteriorT>=0)
            {
                Comprobar(Math::Abs(t-anteriorT-2*(s-anteriorS)/(v+anteriorV))<1e-6,"Integración de tiempo por distancia");
                double masa=masaBase-combustibleAnterior*3600000/43e6;
                double fx=D(fila,"fuerza_traccion_n")/(normal*muX);
                double fy=masa*D(fila,"aceleracion_y_m_s2")/(normal*muY);
                Comprobar(fx*fx+fy*fy<=1.00001,"Adherencia combinada");
                if (config!=1)
                {
                    double voltaje=config==2 ? 400.0 : 144.0;
                    double corriente=D(fila,"corriente_a"), bateria=D(fila,"energia_bateria_neta_j");
                    Comprobar(Math::Abs(bateria-bateriaAnterior-voltaje*corriente*(t-anteriorT))<.001,"Balance de energía de batería");
                    Comprobar(D(fila,"soc")>=.15-1e-7 && D(fila,"soc")<=.98+1e-7,"Límites de SOC de vuelta");
                    Comprobar(corriente<=(config==2 ? 250 : 230)+.01 && corriente>=-(config==2 ? 100 : 120)-.01,"Límites de corriente de vuelta");
                    Comprobar(D(fila,"rpm_ev")<=10000+.001 && D(fila,"potencia_ev_w")<=(config==2 ? 80000 : 25000)+.01,
                        "RPM y potencia del accionamiento eléctrico");
                    regenero=regenero || corriente<-.01;
                    bateriaAnterior=bateria;
                }
                if (config!=2)
                {
                    double combustible=D(fila,"combustible_kwh");
                    Comprobar(Math::Abs((combustible-combustibleAnterior)*3600000-D(fila,"potencia_ice_w")*(t-anteriorT)/.30)<.01,"Balance de combustible de vuelta");
                    combustibleAnterior=combustible;
                }
            }
            anteriorS=s; anteriorT=t; anteriorV=v;
        }
        if (config!=1) Comprobar(regenero,"Regeneración durante una vuelta");
        Comprobar(Math::Abs(D(primero,"velocidad_m_s")-D(fin,"velocidad_m_s"))<1e-8,"Continuidad de meta");
        double total=0;
        auto sectores=datos->TiemposSector(id);
        for each(DataRow^ fila in sectores->Rows) total+=D(fila,"tiempo_s");
        Comprobar(sectores->Rows->Count==3 && Math::Abs(total-D(fin,"tiempo_s"))<1e-7,"Tiempo por sectores");
        tiempos[config-1]=D(fin,"tiempo_s");
        int fino=datos->EjecutarVuelta(config,circuito,1,1,true,0,1);
        auto mayor=datos->MuestrasVuelta(fino);
        double diferencia=Math::Abs(tiempos[config-1]-D(mayor->Rows[mayor->Rows->Count-1],"tiempo_s"));
        Comprobar(diferencia<2.0,"Convergencia espacial de 2 m frente a 1 m");
        log->WriteLine("Mónaco, config {0}: {1:F3} s / diferencia 2–1 m: {2:F3} s",config,tiempos[config-1],diferencia);
    }
    Comprobar(datos->ComparablesVuelta(vueltaBase)->Rows->Count==3,"Cohorte de vuelta por circuito, salida y paso");
    int salida=datos->EjecutarVuelta(3,circuito,1,2,false,0,1);
    auto desdeCero=datos->MuestrasVuelta(salida);
    Comprobar(D(desdeCero->Rows[0],"velocidad_m_s")==0 && D(desdeCero->Rows[desdeCero->Rows->Count-1],"tiempo_s")>tiempos[2]
        && datos->ComparablesVuelta(salida)->Rows->Count==1,"Salida desde reposo separada");
    for each(int parametro in gcnew array<int>{1,2,4,5})
    {
        int id=datos->EjecutarVuelta(3,circuito,1,2,true,parametro,.9);
        auto nueva=datos->MuestrasVuelta(id);
        double cambio=D(nueva->Rows[nueva->Rows->Count-1],"tiempo_s")-tiempos[2];
        Comprobar(Math::Abs(cambio)>.001,"Sensibilidad ante cambio de entrada");
        log->WriteLine("Sensibilidad HEV, parámetro {0}, factor 0.9: {1:+0.000;-0.000} s",parametro,cambio);
    }
    auto csv=Path::Combine(carpeta,"Trazado de prueba.csv");
    auto archivo=gcnew StreamWriter(csv);
    try
    {
        archivo->WriteLine("x,y,z,adherencia,sector");
        for each(DataRow^ p in pista->Rows)
        {
            auto valores=gcnew array<String^>(5);
            auto columnas=gcnew array<String^>{"x_m","y_m","elevacion_m","adherencia","sector"};
            for (int i=0;i<columnas->Length;++i)
                valores[i]=Convert::ToString(p[columnas[i]],System::Globalization::CultureInfo::InvariantCulture);
            archivo->WriteLine(String::Join(",",valores));
        }
    }
    finally { delete archivo; }
    int importado=datos->ImportarCircuito(csv);
    Comprobar(datos->Trayectoria(importado)->Rows->Count==pista->Rows->Count,"Importación CSV conserva la trayectoria");
    auto cn=conexion->Abrir();
    try
    {
        auto cmd=gcnew MySqlCommand("SELECT soc_inicial FROM baterias WHERE id_configuracion=3",cn);
        double inicial=Convert::ToDouble(cmd->ExecuteScalar());
        try
        {
            cmd->CommandText="UPDATE baterias SET soc_inicial=0.2501 WHERE id_configuracion=3";
            cmd->ExecuteNonQuery();
            int restringida=datos->EjecutarVuelta(3,circuito,1,2,true,0,1);
            auto perfil=datos->MuestrasVuelta(restringida);
            double tiempo=D(perfil->Rows[perfil->Rows->Count-1],"tiempo_s");
            Comprobar(tiempo>tiempos[2],"Replanificación por reserva del HEV");
            for each(DataRow^ fila in perfil->Rows)
                Comprobar(D(fila,"soc")>=.25-1e-7,"Respeto de la reserva HEV durante la vuelta corregida");
            log->WriteLine("HEV con SOC inicial de 25.01 %: {0:F3} s, reserva de asistencia respetada",tiempo);
        }
        finally
        {
            cmd->CommandText="UPDATE baterias SET soc_inicial=@inicial WHERE id_configuracion=3";
            cmd->Parameters->AddWithValue("@inicial",inicial);
            try { cmd->ExecuteNonQuery(); } finally { delete cmd; }
        }
    }
    finally { delete cn; }
    datos->EjecutarVuelta(3,circuito,1,2,true,0,1);

    for each(String^ nombre in gcnew array<String^>{"Interlagos"})
    {
        int pistaIncluida=datos->CrearCircuitoIncluido(nombre);
        Comprobar(datos->CrearCircuitoIncluido(nombre)==pistaIncluida,"El trazado incluido se reutiliza");
        auto trazado=datos->Trayectoria(pistaIncluida);
        auto ultimo=trazado->Rows[trazado->Rows->Count-1];
        double longitud=nombre=="Interlagos" ? 4309 : 3337;
        Comprobar(Math::Abs(D(ultimo,"distancia_m")-longitud)<.01 && Convert::ToInt32(ultimo["sector"])==3,
            "Longitud y sectores de "+nombre);
        int vueltaIncluida=0;
        for (int config=1;config<=3;++config)
        {
            vueltaIncluida=datos->EjecutarVuelta(config,pistaIncluida,1,2,true,0,1);
            auto perfil=datos->MuestrasVuelta(vueltaIncluida);
            auto fin=perfil->Rows[perfil->Rows->Count-1];
            double tiempo=D(fin,"tiempo_s"), suma=0;
            for each(DataRow^ s in datos->TiemposSector(vueltaIncluida)->Rows) suma+=D(s,"tiempo_s");
            Comprobar(tiempo>0 && Math::Abs(suma-tiempo)<1e-7 &&
                Math::Abs(D(perfil->Rows[0],"velocidad_m_s")-D(fin,"velocidad_m_s"))<1e-8,"Vuelta completa de "+nombre);
            log->WriteLine("{0}, configuración {1}: {2:F3} s, {3:F1} m",
                gcnew array<Object^>{nombre,config,tiempo,D(fin,"distancia_m")});
        }
        Comprobar(datos->ComparablesVuelta(vueltaIncluida)->Rows->Count==3,"Comparables exclusivos de "+nombre);
    }
}

static void Nativo()
{
    std::vector<PuntoCurva> puntos{ {0,100}, {1000,80}, {2000,50} };
    MotorElectrico electrico(10000,0,2000,puntos,50,.90,1000,3);
    Comprobar(std::abs(electrico.torque(500) - 90) < 1e-10 && electrico.torque(2001) == 0
        && electrico.torqueDisponible(1000,1000) < electrico.torque(1000), "Interpolacion y limites del motor");
    MotorCombustion termico(8000,1000,2000,puntos,.30);
    Componentes p;
    MonoplazaICE ice("ICE",210,70,p,termico);
    MonoplazaEV ev(2,"EV",240,70,p,electrico);
    MonoplazaHEV hev(3,"HEV",260,70,p,termico,electrico);
    const Vehiculo* tipos[]{ &ice,&ev,&hev };
    ev.setMasaPiloto(72);
    hev.setNombre("Hibrido");
    Comprobar(tipos[0]->getTipo() == "ICE" && tipos[1]->getMasaTotal() == 312
        && tipos[2]->getTipo() == "HEV" && hev.getNombre() == "Hibrido"
        && std::abs(hev.calcularPotenciaMasa() - 18000.0/330) < 1e-10, "Herencia, sobrecarga y acceso");
}

static Control^ Buscar(Control^ padre, String^ clave, bool nombre,Type^ tipo=nullptr)
{
    for each (Control^ c in padre->Controls)
    {
        if ((nombre ? c->AccessibleName : c->Text) == clave && (!tipo || tipo->IsInstanceOfType(c))) return c;
        auto encontrado = Buscar(c,clave,nombre,tipo);
        if (encontrado) return encontrado;
    }
    return nullptr;
}

static void Pulsar(MainForm^ ventana, String^ texto)
{
    auto boton = dynamic_cast<Button^>(Buscar(ventana,texto,false));
    Comprobar(boton != nullptr && boton->Enabled, "Control no disponible: " + texto);
    boton->PerformClick();
    Application::DoEvents();
}

static void Capturar(MainForm^ ventana, String^ carpeta, String^ nombre)
{
    Application::DoEvents();
    ventana->Refresh();
    auto imagen = gcnew Bitmap(ventana->Width,ventana->Height);
    try
    {
        ventana->DrawToBitmap(imagen, Rectangle(0,0,imagen->Width,imagen->Height));
        imagen->Save(Path::Combine(carpeta,nombre),ImageFormat::Png);
    }
    finally { delete imagen; }
}

static void EncontrarGraficos(Control^ control, List<Grafico^>^ encontrados)
{
    auto grafico=dynamic_cast<Grafico^>(control);
    if (grafico) encontrados->Add(grafico);
    for each(Control^ hijo in control->Controls) EncontrarGraficos(hijo,encontrados);
}

static void Interfaz(String^ carpeta, StreamWriter^ log, bool alCien)
{
    if (alCien) Comprobar(EscalaWindows::SetThreadDpiAwarenessContext(IntPtr(-1)) != IntPtr::Zero,"Contexto de DPI al 100 %");
    Application::SetUnhandledExceptionMode(UnhandledExceptionMode::ThrowException);
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    auto ventana = gcnew MainForm();
    try
    {
        ventana->Show();
        ventana->ClientSize = alCien ? Drawing::Size(1190,750) : Drawing::Size(1390,830);
        Application::DoEvents();
        auto pantalla = ventana->CreateGraphics();
        try
        {
            log->WriteLine("DPI de la ventana: {0} ({1:F0} %)",pantalla->DpiX,100 * pantalla->DpiX / 96);
            if (alCien) Comprobar(pantalla->DpiX==96,"DPI efectiva de 96");
        }
        finally { delete pantalla; }
        safe_cast<NumericUpDown^>(Buscar(ventana,"Puerto",true))->Value = Decimal(33461);
        Pulsar(ventana,"Conectar");
        Comprobar(Buscar(ventana,"Mapa del circuito",true)!=nullptr,"El circuito es la vista de entrada");
        auto selectorCircuito=safe_cast<ComboBox^>(Buscar(ventana,"Circuito",true,ComboBox::typeid));
        Comprobar(selectorCircuito->Items->Count>=3 && Buscar(ventana,L"Añadir Mónaco",false)==nullptr
            && Buscar(ventana,L"Añadir Interlagos",false)==nullptr && Buscar(ventana,"Crear conceptual",false)==nullptr,
            "Trazados incluidos y circuitos de prueba ocultos");
        auto seleccion=safe_cast<ComboBox^>(Buscar(ventana,"Vuelta",true));
        Comprobar(seleccion->Items->Count>=3,"Vueltas persistidas en la vista de circuito");
        auto graficosCircuito=gcnew List<Grafico^>();
        EncontrarGraficos(ventana,graficosCircuito);
        auto privadoCircuito=System::Reflection::BindingFlags::NonPublic|System::Reflection::BindingFlags::Instance;
        auto campoSeries=Grafico::typeid->GetField("series",privadoCircuito);
        Comprobar(graficosCircuito->Count==2 && safe_cast<List<SerieGrafica^>^>(campoSeries->GetValue(graficosCircuito[0]))->Count==3 &&
            safe_cast<List<SerieGrafica^>^>(campoSeries->GetValue(graficosCircuito[1]))->Count==3,"Perfil y delta superpuestos ICE, EV, HEV");
        safe_cast<ComboBox^>(Buscar(ventana,"Eje X",true))->SelectedIndex=1;
        Pulsar(ventana,"Reproducir");
        auto relojCircuito=DateTime::UtcNow;
        while ((DateTime::UtcNow-relojCircuito).TotalMilliseconds<550)
        {
            Application::DoEvents();
            Thread::Sleep(15);
        }
        auto cursorVuelta=safe_cast<CursorGrafico^>(Grafico::typeid->GetField("estado",privadoCircuito)->GetValue(graficosCircuito[0]));
        Comprobar(cursorVuelta->x>0,"Reproducción de la telemetría por distancia");
        Pulsar(ventana,"Pausar");
        Capturar(ventana,carpeta,"00-circuito.png");
        auto selectorPista=safe_cast<ComboBox^>(Buscar(ventana,"Circuito",true,ComboBox::typeid));
        selectorPista->SelectedIndex=selectorPista->FindStringExact(L"Mónaco");
        Application::DoEvents();
        Comprobar(selectorPista->Text==L"Mónaco" && seleccion->Items->Count>0,"Selección de Mónaco desde la vista");
        Capturar(ventana,carpeta,"00-monaco.png");
        selectorPista->SelectedIndex=selectorPista->FindStringExact("Interlagos");
        Application::DoEvents();
        Comprobar(selectorPista->Text=="Interlagos" && seleccion->Items->Count>0,"Selección de Interlagos desde la vista");
        Capturar(ventana,carpeta,"00-interlagos.png");
        selectorPista->SelectedIndex=0;
        Pulsar(ventana,"Simular vuelta");
        relojCircuito=DateTime::UtcNow;
        auto simular=Buscar(ventana,"Simular vuelta",false);
        while (!simular->Enabled && (DateTime::UtcNow-relojCircuito).TotalSeconds<30)
        {
            Application::DoEvents();
            Thread::Sleep(25);
        }
        Comprobar(simular->Enabled && seleccion->SelectedIndex==0,"Simulación y selección de la vuelta desde Windows Forms");
        int guardada=Convert::ToInt32(seleccion->SelectedValue);
        Pulsar(ventana,"Historial");
        auto historial=safe_cast<DataGridView^>(MainForm::typeid->GetField("tabla",privadoCircuito)->GetValue(ventana));
        for each(DataGridViewRow^ fila in historial->Rows)
            if (Convert::ToInt32(fila->Cells["id"]->Value)==guardada)
            {
                historial->CurrentCell=fila->Cells["id"];
                break;
            }
        Pulsar(ventana,"Abrir telemetría");
        auto reabierta=safe_cast<ComboBox^>(Buscar(ventana,"Vuelta",true));
        Comprobar(Convert::ToInt32(reabierta->SelectedValue)==guardada,"Vuelta reabierta desde Historial");
        Pulsar(ventana,"Dashboard");
        Comprobar(Buscar(ventana,"Ranking por prueba y últimas ejecuciones",false) != nullptr, "Conexion y dashboard");
        Capturar(ventana,carpeta,"01-dashboard.png");
        Pulsar(ventana,"Monoplazas");
        safe_cast<ComboBox^>(Buscar(ventana,"Configuración",true))->SelectedIndex = 2;
        auto subsistema=safe_cast<ComboBox^>(Buscar(ventana,"Subsistema",true));
        for (int i=1;i<subsistema->Items->Count;++i) subsistema->SelectedIndex=i;
        subsistema->SelectedIndex=0;
        Capturar(ventana,carpeta,"02-monoplazas.png");
        Pulsar(ventana,"Simulador");
        Capturar(ventana,carpeta,"03-simulador.png");
        auto reloj = DateTime::UtcNow;
        Pulsar(ventana,"Simular y guardar");
        while (Buscar(ventana,"Variable",true) == nullptr && (DateTime::UtcNow - reloj).TotalSeconds < 20)
        {
            Application::DoEvents();
            Thread::Sleep(25);
        }
        auto estado = Buscar(ventana,"Estado del módulo",true);
        Comprobar(Buscar(ventana,"Variable",true) != nullptr, "Flujo UI de simulacion a telemetria: " + estado->Text);
        auto graficos=gcnew List<Grafico^>();
        EncontrarGraficos(ventana,graficos);
        Comprobar(graficos->Count==2,"Dos gráficos de telemetría");
        auto privados=System::Reflection::BindingFlags::NonPublic | System::Reflection::BindingFlags::Instance;
        auto estadoCursor=Grafico::typeid->GetField("estado",privados);
        auto cursor=safe_cast<CursorGrafico^>(estadoCursor->GetValue(graficos[0]));
        Comprobar(Object::ReferenceEquals(cursor,estadoCursor->GetValue(graficos[1])),"Cursor sincronizado");
        auto grafico=graficos[0];
        Capturar(ventana,carpeta,"04a-velocidad.png");
        auto plot=safe_cast<RectangleF>(Grafico::typeid->GetField("caja",privados)->GetValue(grafico));
        Comprobar(plot.Width>40 && plot.Height>12,"Área interactiva del gráfico");
        auto punto=gcnew MouseEventArgs(MouseButtons::None,0,static_cast<int>(plot.Left+plot.Width/2),
            static_cast<int>(plot.Top+plot.Height/2),0);
        Grafico::typeid->GetMethod("OnMouseMove",privados)->Invoke(grafico,gcnew array<Object^>{punto});
        Comprobar(!Single::IsNaN(cursor->x),"Lectura del cursor");
        auto rueda=gcnew MouseEventArgs(MouseButtons::None,0,punto->X,punto->Y,120);
        Grafico::typeid->GetMethod("OnMouseWheel",privados)->Invoke(grafico,gcnew array<Object^>{rueda});
        Comprobar(!Single::IsNaN(cursor->inicio) && cursor->fin>cursor->inicio,"Zoom sincronizado");
        Capturar(ventana,carpeta,"04-telemetria.png");
        Pulsar(ventana,"Restablecer vista");
        Comprobar(Single::IsNaN(cursor->inicio),"Restablecimiento del zoom");
        safe_cast<ComboBox^>(Buscar(ventana,"Variable",true))->SelectedIndex = 6;
        Capturar(ventana,carpeta,"04b-potencia.png");
        Pulsar(ventana,"Historial");
        Capturar(ventana,carpeta,"07-historial.png");
        Pulsar(ventana,"Comparar este contexto");
        Comprobar(Buscar(ventana,"Estadísticas bajo un mismo contexto de ensayo",false) != nullptr,
            "Comparacion desde historial: " + estado->Text);
        auto selectorReferencia=safe_cast<ComboBox^>(Buscar(ventana,"Corrida de referencia",true,ComboBox::typeid));
        Comprobar(selectorReferencia->SelectedValue!=nullptr && Convert::ToInt32(selectorReferencia->SelectedValue)>0
            && selectorReferencia->Text->StartsWith("#"),"Referencia de comparación visible y seleccionada");
        graficos->Clear();
        EncontrarGraficos(ventana,graficos);
        auto series=Grafico::typeid->GetField("series",privados);
        Comprobar(graficos->Count==1 && safe_cast<List<SerieGrafica^>^>(series->GetValue(graficos[0]))->Count==3,
            "Superposición de ICE, EV y HEV");
        Capturar(ventana,carpeta,"05-comparador.png");
        Pulsar(ventana,"Optimización");
        Pulsar(ventana,"Ejecutar barrido");
        reloj = DateTime::UtcNow;
        auto boton = Buscar(ventana,"Ejecutar barrido",false);
        while (!boton->Enabled && (DateTime::UtcNow - reloj).TotalSeconds < 20)
        {
            Application::DoEvents();
            Thread::Sleep(25);
        }
        Comprobar(boton->Enabled, "Finalizacion de barrido lanzado en UI");
        Comprobar(estado->Text->StartsWith("Ejecuciones guardadas: 3"), "Persistencia del barrido: " + estado->Text);
        graficos->Clear();
        EncontrarGraficos(ventana,graficos);
        auto puntos=safe_cast<List<SerieGrafica^>^>(series->GetValue(graficos[0]));
        Comprobar(puntos->Count==1 && puntos[0]->puntos->Count==3,"Curva de sensibilidad con tres variantes");
        Capturar(ventana,carpeta,"06-optimizacion.png");
        Pulsar(ventana,"Base de datos");
        Pulsar(ventana,"Actualizar recuento");
        Comprobar(Buscar(ventana,"Tablas verificadas",true)->AccessibleDescription=="26 / 26","Recuento desde MySQL");
        Capturar(ventana,carpeta,"08-base-de-datos.png");
        ventana->Size=ventana->MinimumSize;
        Pulsar(ventana,"Dashboard");
        Capturar(ventana,carpeta,"09-ventana-minima.png");
    }
    catch (Exception^ ex)
    {
        try { delete ventana; }
        catch (Exception^) {}
        throw gcnew InvalidOperationException("Fallo en la prueba de interfaz.",ex);
    }
    delete ventana;
}

[STAThreadAttribute]
int main(array<String^>^ argumentos)
{
    if (argumentos->Length < 2 || argumentos->Length > 3) return 2;
    auto log = gcnew StreamWriter(argumentos[0],false);
    log->AutoFlush = true;
    try
    {
        Directory::CreateDirectory(argumentos[1]);
        if (argumentos->Length==3 && argumentos[2]=="100")
        {
            Interfaz(argumentos[1],log,true);
            log->WriteLine("Nueve módulos, reproducción, zoom y cursores sincronizados verificados al 100 %.");
            return 0;
        }
        Nativo();
        auto conexion = gcnew ConexionMySQL("root","",33461);
        bool tablas;
        String^ version = conexion->ProbarConexion(tablas);
        Comprobar(tablas, "Esquema base");
        log->WriteLine("MySQL " + version + " / 21 tablas");
        bool denegado = false;
        try
        {
            auto invalida = gcnew ConexionMySQL("apex_usuario_inexistente","",33461);
            invalida->ProbarConexion(tablas);
        }
        catch (MySqlException^ ex) { denegado = ex->Number == 1045; }
        Comprobar(denegado,"Manejo de autenticacion fallida");
        auto parcial = gcnew ConexionMySQL("apex_incompleto","",33461);
        parcial->ProbarConexion(tablas);
        Comprobar(!tablas, "Tabla inaccesible: deteccion no destructiva");
        log->WriteLine("Autenticacion y esquema incompleto verificados");
        auto datos = gcnew Repositorio(conexion);
        Comprobar(datos->Configuraciones()->Rows->Count == 3, "Carga de las tres configuraciones");
        double tiempos[3]{};
        for (int config = 1; config <= 3; ++config)
        {
            for (int prueba = 1; prueba <= 3; ++prueba)
            {
                int id = datos->Ejecutar(config,prueba,1,.01,0,0,1);
                auto tabla = datos->TelemetriaGuardada(id);
                auto fin = tabla->Rows[tabla->Rows->Count - 1];
                auto ranking = datos->Estadisticas(prueba,1,0,"",id);
                Comprobar(ranking->Rows->Count >= 1 && tabla->Rows->Count > 10
                    && datos->Entradas(id)->Contains("huella_configuracion"), "Persistencia, snapshot y agrupamiento");
                for each (DataRow^ fila in tabla->Rows)
                {
                    double normal = D(fila,"carga_delantera_n") + D(fila,"carga_trasera_n");
                    Comprobar(D(fila,"carga_delantera_n") >= 0 && D(fila,"carga_trasera_n") >= 0 && normal > 0
                        && Math::Abs(D(fila,"fuerza_traccion_n")) <= (prueba == 1 ? D(fila,"carga_trasera_n") : normal) * 1.45 + .01,
                        "Adherencia y cargas");
                    if (config != 1 && prueba != 2)
                        Comprobar(D(fila,"soc") >= .15 - 1e-9 && D(fila,"soc") <= .98 + 1e-9
                            && Math::Abs(D(fila,"corriente_a")) <= (config == 2 ? 250 : 230) + 1e-6,
                            "Limites de SOC y corriente");
                    if (!fila->IsNull("potencia_ice_w")) Comprobar(D(fila,"potencia_ice_w") <= 65000.01, "Potencia ICE");
                    if (!fila->IsNull("potencia_ev_w"))
                        Comprobar(D(fila,"potencia_ev_w") <= (config == 2 ? 80000.01 : 25000.01), "Potencia EV");
                }
                if (prueba == 1)
                {
                    tiempos[config - 1] = D(fin,"tiempo_s");
                    Comprobar(Math::Abs(D(fin,"distancia_m") - 75) < 1e-8 && D(fin,"velocidad_m_s") > 10, "Meta de 75 m");
                }
                if (prueba == 2) Comprobar(D(fin,"aceleracion_y_m_s2") > FSAE::g, "Equilibrio lateral");
                if (prueba == 3)
                {
                    Comprobar(D(fin,"velocidad_m_s") == 0 && D(fin,"aceleracion_x_m_s2") < 0, "Frenado");
                    if (config != 1) Comprobar(D(fin,"energia_bateria_neta_j") < 0, "Regeneracion de energia");
                }
                log->WriteLine("Config {0} / prueba {1} / #{2} / {3} muestras / {4:F4} s / {5:F3} m / {6:F2} km/h",
                    gcnew array<Object^>{config,prueba,id,tabla->Rows->Count,D(fin,"tiempo_s"),D(fin,"distancia_m"),3.6 * D(fin,"velocidad_m_s")});
            }
            int fino = datos->Ejecutar(config,1,1,.005,0,0,1);
            auto muestras = datos->TelemetriaGuardada(fino);
            double diferencia = Math::Abs(D(muestras->Rows[muestras->Rows->Count-1],"tiempo_s") - tiempos[config-1]);
            Comprobar(diferencia < .05, "Sensibilidad temporal");
            log->WriteLine("Sensibilidad 10 vs 5 ms / config {0}: {1:F5} s",config,diferencia);
        }
        Comprobar(datos->Estadisticas(1,1,0,"",0)->Rows->Count == 3, "Ranking comun para ICE, EV y HEV");
        Comprobar(datos->Estadisticas(1,2,0,"",0)->Rows->Count == 0, "Separacion de condiciones");
        Comprobar(datos->Estadisticas(1,1,0,"HEV",0)->Rows->Count == 1, "Filtro por propulsión");
        int frenado = datos->Ejecutar(2,3,1,.01,70,0,1);
        auto inicio = datos->TelemetriaGuardada(frenado)->Rows[0];
        Comprobar(Math::Abs(D(inicio,"velocidad_m_s") * 3.6 - 70) < 1e-6
            && datos->Estadisticas(3,1,0,"",frenado)->Rows->Count == 1, "Velocidad personalizada y contexto");
        int ambiente = datos->EjecutarAjustado(1,1,4,.01,0,0,1,33,1.05,2.5,3,.82);
        String^ entradaAmbiente=datos->Entradas(ambiente);
        Comprobar(entradaAmbiente->Contains("\"temperatura_ambiente_c\": 33")
            && entradaAmbiente->Contains("\"viento_frontal_m_s\": 3")
            && entradaAmbiente->Contains("\"factor_adherencia\": 0.82"),
            "Persistencia de las condiciones ambientales personalizadas");
        auto lecturaAmbiente=conexion->Abrir();
        try
        {
            auto comandoAmbiente=gcnew MySqlCommand("SELECT temperatura_ambiente_c,pendiente_rad,factor_adherencia "
                "FROM condiciones_prueba WHERE id_condicion=4",lecturaAmbiente);
            auto valoresAmbiente=comandoAmbiente->ExecuteReader();
            try
            {
                Comprobar(valoresAmbiente->Read() && Convert::ToDouble(valoresAmbiente["temperatura_ambiente_c"])==25
                    && Convert::ToDouble(valoresAmbiente["pendiente_rad"])==.05
                    && Convert::ToDouble(valoresAmbiente["factor_adherencia"])==1,
                    "La simulacion no modifica las condiciones guardadas");
            }
            finally { delete valoresAmbiente; delete comandoAmbiente; }
        }
        finally { delete lecturaAmbiente; }

        auto cn = conexion->Abrir();
        try
        {
            auto comando = gcnew MySqlCommand("SELECT COUNT(*) FROM simulaciones",cn);
            int antes = Convert::ToInt32(comando->ExecuteScalar());
            comando->CommandText = "CREATE TRIGGER prueba_rollback BEFORE INSERT ON telemetria FOR EACH ROW "
                "SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Prueba de rollback'";
            comando->ExecuteNonQuery();
            try
            {
                bool revirtio = false;
                try { datos->Ejecutar(1,1,1,.01,0,0,1); }
                catch (MySqlException^ ex) { revirtio = ex->Number == 1644; }
                comando->CommandText = "SELECT COUNT(*) FROM simulaciones";
                Comprobar(revirtio && Convert::ToInt32(comando->ExecuteScalar()) == antes,"Rollback sin simulacion parcial");
            }
            finally
            {
                comando->CommandText = "DROP TRIGGER prueba_rollback";
                comando->ExecuteNonQuery();
                delete comando;
            }
        }
        finally { delete cn; }
        log->WriteLine("Rankings, filtros, velocidad de inicio y rollback verificados");
        VerificarVueltas(datos,conexion,log,argumentos[1]);
        log->Flush();
        Interfaz(argumentos[1],log,false);
        log->WriteLine("Navegacion, simulacion, telemetria, comparacion y barrido en interfaz verificados");
        return 0;
    }
    catch (Exception^ e)
    {
        log->WriteLine(e->ToString());
        return 1;
    }
    finally { delete log; }
}

