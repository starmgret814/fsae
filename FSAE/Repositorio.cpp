#define NOMINMAX
#include <msclr/marshal_cppstd.h>
#include "Repositorio.h"
#include <memory>
#include <msclr/marshal_cppstd.h>
#using <System.Web.Extensions.dll>

using namespace System::Text;
using namespace System::Security::Cryptography;
using namespace System::Web::Script::Serialization;
using namespace System::Globalization;

namespace FSAE
{
    double Repositorio::D(DataRow^ fila, String^ campo) { return Convert::ToDouble(fila[campo]); }

    DataRow^ Repositorio::Unica(DataTable^ tabla)
    {
        if (tabla->Rows->Count != 1)
            throw gcnew InvalidOperationException("Faltan parametros requeridos en " + tabla->TableName + ".");
        return tabla->Rows[0];
    }

    String^ Repositorio::Json(DataTable^ tabla)
    {
        auto datos = gcnew List<Dictionary<String^, Object^>^>();
        for each (DataRow^ fila in tabla->Rows)
        {
            auto campos = gcnew Dictionary<String^, Object^>();
            for each (DataColumn^ columna in tabla->Columns)
                campos->Add(columna->ColumnName, fila->IsNull(columna) ? nullptr : fila[columna]);
            datos->Add(campos);
        }
        return (gcnew JavaScriptSerializer())->Serialize(datos);
    }

    String^ Repositorio::Huella(String^ texto)
    {
        SHA256^ sha = SHA256::Create();
        try { return BitConverter::ToString(sha->ComputeHash(Encoding::UTF8->GetBytes(texto)))->Replace("-", ""); }
        finally { delete sha; }
    }

    void Repositorio::Agregar(MySqlCommand^ cmd, String^ nombre, Object^ valor)
    {
        cmd->Parameters->AddWithValue(nombre, valor == nullptr ? DBNull::Value : valor);
    }

    MySqlCommand^ Repositorio::Comando(MySqlConnection^ cn, MySqlTransaction^ tx,
        String^ sql, array<String^>^ nombres, array<Object^>^ valores)
    {
        auto cmd = gcnew MySqlCommand(sql, cn, tx);
        for (int i = 0; nombres != nullptr && i < nombres->Length; ++i) Agregar(cmd, nombres[i], valores[i]);
        return cmd;
    }

    DataTable^ Repositorio::Leer(MySqlConnection^ cn, MySqlTransaction^ tx, String^ sql,
        array<String^>^ nombres, array<Object^>^ valores)
    {
        auto cmd = Comando(cn, tx, sql, nombres, valores);
        try
        {
            auto datos = gcnew DataTable();
            auto lector = cmd->ExecuteReader();
            try { datos->Load(lector); }
            finally { delete lector; }
            return datos;
        }
        finally { delete cmd; }
    }

    bool Repositorio::TieneTrazabilidad(MySqlConnection^ cn)
    {
        auto tabla = Leer(cn, nullptr, "SELECT COUNT(*) AS n FROM information_schema.columns "
            "WHERE table_schema=DATABASE() AND table_name='simulaciones' AND column_name IN "
            "('entradas','contexto','variante')", nullptr, nullptr);
        return Convert::ToInt32(tabla->Rows[0]["n"]) == 3;
    }

    bool Repositorio::TieneTrazabilidad()
    {
        auto cn = origen->Abrir();
        try { return TieneTrazabilidad(cn); }
        finally { delete cn; }
    }

    void Repositorio::ExigirTrazabilidad(MySqlConnection^ cn)
    {
        if (!TieneTrazabilidad(cn))
            throw gcnew InvalidOperationException("Ejecuta FSAE/trazabilidad.sql en MySQL para guardar nuevas simulaciones.");
    }

    DataTable^ Repositorio::Configuraciones()
    {
        auto cn = origen->Abrir();
        try { return Leer(cn, nullptr, "SELECT c.id_configuracion AS id, "
            "CONCAT(m.nombre,' / ',c.nombre) AS nombre FROM configuraciones c "
            "JOIN monoplazas m USING(id_monoplaza) ORDER BY FIELD(m.tipo,'ICE','EV','HEV'), c.id_configuracion", nullptr, nullptr); }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Pruebas()
    {
        auto cn = origen->Abrir();
        try { return Leer(cn, nullptr, "SELECT id_prueba AS id,nombre,tipo,distancia_m,radio_curvatura_m,"
            "velocidad_inicial_m_s*3.6 AS inicio_kmh FROM pruebas WHERE tipo<>'CIRCUITO' ORDER BY id_prueba", nullptr, nullptr); }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Condiciones()
    {
        auto cn = origen->Abrir();
        try { return Leer(cn, nullptr, "SELECT id_condicion AS id,nombre,temperatura_ambiente_c,densidad_aire_kg_m3,"
            "DEGREES(pendiente_rad) AS pendiente_grados,viento_frontal_m_s,factor_adherencia "
            "FROM condiciones_prueba ORDER BY id_condicion", nullptr, nullptr); }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Curvas(int id)
    {
        auto cn = origen->Abrir();
        try { return Leer(cn, nullptr, "SELECT m.nombre AS motor,m.tipo,cv.rpm,cv.torque_nm,"
            "cv.torque_nm*cv.rpm*2*PI()/60000 AS potencia_kw FROM configuracion_motores cm "
            "JOIN motores m USING(id_motor) JOIN curvas_motor cv USING(id_motor) "
            "WHERE cm.id_configuracion=@id ORDER BY m.tipo,cv.rpm", gcnew array<String^>{"@id"}, gcnew array<Object^>{id}); }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Ficha(int id)
    {
        auto cn = origen->Abrir();
        try
        {
            return Leer(cn, nullptr, "SELECT m.tipo,m.nombre AS monoplaza,c.nombre AS configuracion,"
                "c.masa_vehiculo_kg,c.masa_piloto_kg,c.traccion,c.origen,"
                "c.distancia_ejes_m,c.altura_cg_m,c.distribucion_delantera,"
                "a.area_frontal_m2,a.coef_arrastre,a.coef_carga_aero,n.adherencia_longitudinal,n.adherencia_lateral,"
                "f.torque_max_total_nm,t.relacion_final,b.voltaje_nominal_v*b.capacidad_ah/1000 AS bateria_kwh,"
                "d.masa_combustible_inicial_kg, p.potencia_kw,"
                "p.potencia_kw*1000/(c.masa_piloto_kg+c.masa_vehiculo_kg) AS potencia_masa_w_kg "
                "FROM configuraciones c JOIN monoplazas m USING(id_monoplaza) "
                "JOIN aerodinamica a USING(id_configuracion) JOIN neumaticos n USING(id_configuracion) "
                "JOIN frenos f USING(id_configuracion) JOIN transmisiones t USING(id_configuracion) "
                "LEFT JOIN baterias b USING(id_configuracion) LEFT JOIN depositos d USING(id_configuracion) "
                "JOIN (SELECT cm.id_configuracion,SUM(mt.potencia_max_kw) AS potencia_kw "
                "FROM configuracion_motores cm JOIN motores mt USING(id_motor) GROUP BY cm.id_configuracion) p USING(id_configuracion) "
                "WHERE c.id_configuracion=@id", gcnew array<String^>{"@id"}, gcnew array<Object^>{id});
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Historial(int configuracion, int prueba, int condicion, String^ tipo)
    {
        auto cn = origen->Abrir();
        try
        {
            bool traza = TieneTrazabilidad(cn);
            String^ extra = traza ? "COALESCE(s.variante,'Legado') AS variante," : "'Legado' AS variante,";
            String^ arquitectura = traza ? "COALESCE(s.entradas->>'$.configuracion[0].tipo',m.tipo)" : "m.tipo";
            String^ etiquetas = traza ?
                "COALESCE(s.entradas->>'$.configuracion[0].vehiculo',m.nombre) AS vehiculo,"
                "COALESCE(s.entradas->>'$.configuracion[0].nombre',c.nombre) AS configuracion,"
                "COALESCE(s.entradas->>'$.prueba[0].nombre',p.nombre) AS prueba,"
                "COALESCE(s.entradas->>'$.ambiente[0].nombre',k.nombre) AS condicion," :
                "m.nombre AS vehiculo,c.nombre AS configuracion,p.nombre AS prueba,k.nombre AS condicion,";
            return Leer(cn, nullptr, "SELECT s.id_simulacion AS id,s.id_prueba,s.id_condicion,s.id_configuracion,s.paso_temporal_s,"
                + arquitectura + " AS tipo,p.tipo AS tipo_prueba," + etiquetas + extra + "s.fecha,s.modelo_version AS modelo,"
                "r.tiempo_total_s AS tiempo_s,r.distancia_total_m AS distancia_m, r.velocidad_maxima_m_s*3.6 AS max_kmh,"
                "r.velocidad_final_m_s*3.6 AS final_kmh,r.aceleracion_long_max_m_s2 AS ax_m_s2,r.aceleracion_lat_max_m_s2 AS ay_m_s2,"
                "r.potencia_maxima_w/1000 AS pico_kw,r.combustible_consumido_kg AS combustible_kg,"
                "r.energia_bateria_neta_j/3600000 AS bateria_kwh,"
                "(COALESCE(r.energia_combustible_j,0)+COALESCE(r.energia_bateria_neta_j,0))/3600000 AS neta_kwh "
                "FROM simulaciones s JOIN resultados r USING(id_simulacion) JOIN configuraciones c USING(id_configuracion) "
                "JOIN monoplazas m USING(id_monoplaza) JOIN pruebas p USING(id_prueba) JOIN condiciones_prueba k USING(id_condicion) "
                "WHERE s.estado='COMPLETADA' AND (@c=0 OR s.id_configuracion=@c) AND (@p=0 OR s.id_prueba=@p) "
                "AND (@k=0 OR s.id_condicion=@k) AND (@t='' OR " + arquitectura + "=@t) ORDER BY s.id_simulacion DESC LIMIT 500",
                gcnew array<String^>{"@c","@p","@k","@t"}, gcnew array<Object^>{configuracion,prueba,condicion,tipo});
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::TelemetriaGuardada(int id)
    {
        auto cn = origen->Abrir();
        try { return Leer(cn, nullptr, "SELECT *,velocidad_m_s*3.6 AS velocidad_kmh,"
            "(COALESCE(potencia_ice_w,0)+COALESCE(potencia_ev_w,0))/1000 AS potencia_kw,"
            "energia_bateria_neta_j/3600000 AS bateria_kwh FROM telemetria "
            "WHERE id_simulacion=@id ORDER BY numero_muestra", gcnew array<String^>{"@id"}, gcnew array<Object^>{id}); }
        finally { delete cn; }
    }

    String^ Repositorio::Entradas(int id)
    {
        auto cn = origen->Abrir();
        try
        {
            if (!TieneTrazabilidad(cn)) return "Esta simulacion precede al registro de entradas.";
            auto tabla = Leer(cn, nullptr, "SELECT entradas FROM simulaciones WHERE id_simulacion=@id",
                gcnew array<String^>{"@id"}, gcnew array<Object^>{id});
            auto fila = Unica(tabla);
            return fila->IsNull("entradas") ? "Esta simulacion precede al registro de entradas." : Convert::ToString(fila["entradas"]);
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Estadisticas(int prueba, int condicion, int configuracion, String^ tipo, int referencia)
    {
        auto cn = origen->Abrir();
        try
        {
            if (!TieneTrazabilidad(cn)) return gcnew DataTable();
            return Leer(cn, nullptr, "WITH grupo AS (SELECT contexto FROM simulaciones "
                "WHERE id_prueba=@p AND id_condicion=@k AND contexto IS NOT NULL AND "
                "((@ref=0 AND variante='Base') OR id_simulacion=@ref) ORDER BY id_simulacion DESC LIMIT 1),"
                "datos AS (SELECT s.entradas->>'$.configuracion[0].tipo' AS tipo,s.id_configuracion,"
                "JSON_UNQUOTE(JSON_EXTRACT(s.entradas,'$.configuracion[0].vehiculo')) AS vehiculo,"
                "JSON_UNQUOTE(JSON_EXTRACT(s.entradas,'$.configuracion[0].nombre')) AS configuracion,"
                "s.variante,JSON_UNQUOTE(JSON_EXTRACT(s.entradas,'$.huella_configuracion')) AS revision,"
                "IF(s.entradas->>'$.prueba[0].tipo'='FRENADO','m','s') AS unidad,"
                "CASE WHEN s.entradas->>'$.prueba[0].tipo'='FRENADO' THEN r.distancia_total_m ELSE r.tiempo_total_s END AS metrica,"
                "r.combustible_consumido_kg AS combustible,r.energia_bateria_neta_j/3600000 AS bateria,"
                "(COALESCE(r.energia_combustible_j,0)+COALESCE(r.energia_bateria_neta_j,0))/3600000 AS energia "
                "FROM simulaciones s JOIN grupo g ON g.contexto=s.contexto JOIN resultados r USING(id_simulacion) "
                "WHERE s.estado='COMPLETADA' AND s.id_prueba=@p AND s.id_condicion=@k "
                "AND (@c=0 OR s.id_configuracion=@c) AND (@t='' OR s.entradas->>'$.configuracion[0].tipo'=@t) "
                "AND (@ref<>0 OR s.variante='Base')),"
                "agregado AS (SELECT tipo,id_configuracion,vehiculo,configuracion,variante,unidad,LEFT(revision,8) AS version,"
                "COUNT(*) AS pruebas,MIN(metrica) AS minimo,MAX(metrica) AS maximo,AVG(metrica) AS promedio,"
                "STDDEV_POP(metrica) AS desviacion,AVG(combustible) AS combustible_kg,"
                "AVG(bateria) AS bateria_kwh,AVG(energia) AS energia_kwh "
                "FROM datos GROUP BY tipo,id_configuracion,vehiculo,configuracion,variante,unidad,revision) "
                "SELECT DENSE_RANK() OVER(ORDER BY promedio) AS puesto, agregado.*,"
                "100*(promedio/NULLIF(MIN(promedio) OVER(),0)-1) AS diferencia_pct FROM agregado "
                "ORDER BY puesto,id_configuracion,variante",
                gcnew array<String^>{"@p","@k","@c","@t","@ref"},
                gcnew array<Object^>{prueba,condicion,configuracion,tipo,referencia});
        }
        finally { delete cn; }
    }
}

namespace FSAE
{
    int Repositorio::Ejecutar(int configuracion, int prueba, int condicion, double paso,
        double velocidadKmh, int parametro, double factor)
    {
        return EjecutarInterno(configuracion,prueba,condicion,paso,velocidadKmh,parametro,factor,0,false,false,0,0,0,0,0);
    }

    int Repositorio::EjecutarAjustado(int configuracion, int prueba, int condicion, double paso,
        double velocidadKmh, int parametro, double factor, double temperatura, double densidad,
        double pendienteGrados, double viento, double adherencia)
    {
        return EjecutarInterno(configuracion,prueba,condicion,paso,velocidadKmh,parametro,factor,0,false,true,
            temperatura,densidad,pendienteGrados,viento,adherencia);
    }

    int Repositorio::EjecutarVuelta(int configuracion, int circuito, int condicion, double paso,
        bool lanzada, int parametro, double factor)
    {
        if (circuito<=0) throw gcnew ArgumentException("Selecciona un circuito.");
        return EjecutarInterno(configuracion,0,condicion,paso,0,parametro,factor,circuito,lanzada,false,0,0,0,0,0);
    }

    int Repositorio::EjecutarVueltaAjustada(int configuracion, int circuito, int condicion, double paso,
        bool lanzada, int parametro, double factor, double temperatura, double densidad,
        double pendienteGrados, double viento, double adherencia)
    {
        if (circuito<=0) throw gcnew ArgumentException("Selecciona un circuito.");
        return EjecutarInterno(configuracion,0,condicion,paso,0,parametro,factor,circuito,lanzada,true,
            temperatura,densidad,pendienteGrados,viento,adherencia);
    }

    int Repositorio::EjecutarInterno(int configuracion, int prueba, int condicion, double paso,
        double velocidadKmh, int parametro, double factor, int idCircuito, bool lanzada, bool ajustarAmbiente,
        double temperatura, double densidad, double pendienteGrados, double viento, double adherencia)
    {
        bool vuelta=idCircuito>0;
        if (!std::isfinite(paso) || (vuelta ? paso<.5 || paso>10 : paso<.001 || paso>.1) || !std::isfinite(velocidadKmh)
            || velocidadKmh < 0 || velocidadKmh > 300 || parametro < 0 || parametro > (vuelta ? 5 : 3)
            || !std::isfinite(factor) || factor < 0.5 || factor > 1.5)
            throw gcnew ArgumentException("Revisa el paso, la velocidad y el factor de estudio.");
        auto cn = origen->Abrir();
        try
        {
            ExigirTrazabilidad(cn);
            if (vuelta && !TieneCircuitos(cn))
                throw gcnew InvalidOperationException("Aplica circuitos.sql para guardar vueltas.");
            auto tx = cn->BeginTransaction(IsolationLevel::RepeatableRead);
            try
            {
                auto id = gcnew array<String^>{"@id"};
                auto cfg = gcnew array<Object^>{configuracion};
                auto central = Leer(cn, tx, "SELECT c.*,m.nombre AS vehiculo,m.tipo FROM configuraciones c "
                    "JOIN monoplazas m USING(id_monoplaza) WHERE c.id_configuracion=@id", id, cfg);
                auto aero = Leer(cn, tx, "SELECT * FROM aerodinamica WHERE id_configuracion=@id", id, cfg);
                auto gomas = Leer(cn, tx, "SELECT * FROM neumaticos WHERE id_configuracion=@id", id, cfg);
                auto frenos = Leer(cn, tx, "SELECT * FROM frenos WHERE id_configuracion=@id", id, cfg);
                auto caja = Leer(cn, tx, "SELECT * FROM transmisiones WHERE id_configuracion=@id", id, cfg);
                auto marchas = Leer(cn, tx, "SELECT ma.* FROM marchas ma JOIN transmisiones t USING(id_transmision) "
                    "WHERE t.id_configuracion=@id ORDER BY ma.numero_marcha", id, cfg);
                auto motores = Leer(cn, tx, "SELECT m.*, cm.relacion_fija, i.eficiencia_termica,"
                    "i.cilindrada_cm3,i.numero_cilindros,i.relacion_compresion,e.voltaje_nominal_v,e.corriente_max_a,"
                    "e.eficiencia_motor,e.eficiencia_inversor,e.potencia_regenerativa_max_kw "
                    "FROM configuracion_motores cm JOIN motores m USING(id_motor) "
                    "LEFT JOIN motores_ice i ON i.id_motor=m.id_motor LEFT JOIN motores_ev e ON e.id_motor=m.id_motor "
                    "WHERE cm.id_configuracion=@id ORDER BY m.tipo", id, cfg);
                auto curvas = Leer(cn, tx, "SELECT cv.* FROM curvas_motor cv JOIN configuracion_motores cm USING(id_motor) "
                    "WHERE cm.id_configuracion=@id ORDER BY cv.id_motor,cv.rpm", id, cfg);
                auto baterias = Leer(cn, tx, "SELECT * FROM baterias WHERE id_configuracion=@id", id, cfg);
                auto depositos = Leer(cn, tx, "SELECT d.*,f.nombre,f.densidad_kg_l,f.pci_mj_kg FROM depositos d "
                    "JOIN combustibles f USING(id_combustible) WHERE d.id_configuracion=@id", id, cfg);
                auto estrategias = Leer(cn, tx, "SELECT * FROM estrategias_hibridas WHERE id_configuracion=@id", id, cfg);
                auto ensayos = vuelta ? Leer(cn,tx,"SELECT * FROM pruebas WHERE tipo='CIRCUITO'",nullptr,nullptr) :
                    Leer(cn,tx,"SELECT * FROM pruebas WHERE id_prueba=@id",id,gcnew array<Object^>{prueba});
                if (vuelta) prueba=Convert::ToInt32(Unica(ensayos)["id_prueba"]);
                auto ambiente = Leer(cn, tx, "SELECT * FROM condiciones_prueba WHERE id_condicion=@id", id, gcnew array<Object^>{condicion});
                if (ajustarAmbiente)
                {
                    if (!std::isfinite(temperatura) || temperatura<=-273.15 || !std::isfinite(densidad) || densidad<=0
                        || !std::isfinite(pendienteGrados) || std::abs(pendienteGrados)>=90
                        || !std::isfinite(viento) || !std::isfinite(adherencia) || adherencia<=0)
                        throw gcnew ArgumentException("Revisa temperatura, densidad, pendiente, viento y adherencia.");
                    auto ambienteFila=Unica(ambiente);
                    ambienteFila["temperatura_ambiente_c"]=temperatura;
                    ambienteFila["densidad_aire_kg_m3"]=densidad;
                    ambienteFila["pendiente_rad"]=pendienteGrados*Math::PI/180.0;
                    ambienteFila["viento_frontal_m_s"]=viento;
                    ambienteFila["factor_adherencia"]=adherencia;
                }

                central->TableName = "configuraciones";
                aero->TableName = "aerodinamica";
                gomas->TableName = "neumaticos";
                frenos->TableName = "frenos";
                caja->TableName = "transmisiones";
                baterias->TableName = "baterias";
                depositos->TableName = "depositos";
                estrategias->TableName = "estrategias_hibridas";
                ensayos->TableName = "pruebas";
                ambiente->TableName = "condiciones_prueba";
                auto f = Unica(central);
                auto a = Unica(aero);
                auto n = Unica(gomas);
                auto b = Unica(frenos);
                auto t = Unica(caja);
                auto e = Unica(ensayos);
                auto k = Unica(ambiente);
                String^ traccion = Convert::ToString(f["traccion"]);
                String^ arquitectura = Convert::ToString(f["tipo"]);
                String^ nombre = Convert::ToString(f["vehiculo"]);
                double masa = D(f, "masa_vehiculo_kg"), piloto = D(f, "masa_piloto_kg");

                Componentes partes;
                partes.chasis = { D(f,"distancia_ejes_m"), D(f,"altura_cg_m"), D(f,"distribucion_delantera"),
                    traccion == "RWD" ? Chasis::RWD : traccion == "FWD" ? Chasis::FWD : Chasis::AWD };
                partes.aero = { D(a,"area_frontal_m2"), D(a,"coef_arrastre"), D(a,"coef_carga_aero"), D(a,"balance_delantero") };
                partes.neumaticos = { D(n,"radio_efectivo_m"), D(n,"adherencia_longitudinal"), D(n,"adherencia_lateral"), D(n,"coef_rodadura") };
                partes.frenos = { D(b,"torque_max_total_nm"), D(b,"reparto_delantero") };
                partes.caja = { D(t,"relacion_final"), D(t,"eficiencia_mecanica"), D(t,"rpm_cambio"), D(t,"tiempo_cambio_s"), {} };
                for each (DataRow^ marcha in marchas->Rows)
                    partes.caja.marchas.push_back(D(marcha,"relacion"));

                MotorCombustion ice;
                MotorElectrico ev;
                for each (DataRow^ m in motores->Rows)
                {
                    std::vector<PuntoCurva> puntos;
                    for each (DataRow^ punto in curvas->Rows)
                        if (D(punto,"id_motor") == D(m,"id_motor")) puntos.push_back({ D(punto,"rpm"), D(punto,"torque_nm") });
                    double potencia = D(m,"potencia_max_kw") * 1000;
                    double minimo = D(m,"rpm_min"), maximo = D(m,"rpm_max");
                    if (Convert::ToString(m["tipo"]) == "ICE")
                    {
                        if (m->IsNull("eficiencia_termica")) throw gcnew InvalidOperationException("Falta el detalle del motor ICE.");
                        ice = MotorCombustion(potencia, minimo, maximo, puntos, D(m,"eficiencia_termica"));
                    }
                    else
                    {
                        if (m->IsNull("corriente_max_a")) throw gcnew InvalidOperationException("Falta el detalle del motor EV.");
                        ev = MotorElectrico(potencia, minimo, maximo, puntos, D(m,"corriente_max_a"),
                            D(m,"eficiencia_motor") * D(m,"eficiencia_inversor"),
                            D(m,"potencia_regenerativa_max_kw") * 1000, D(m,"relacion_fija"));
                    }
                }
                bool esICE = arquitectura != "EV";
                bool esEV = arquitectura != "ICE";
                if ((ice.potenciaNominal() > 0) != esICE || (ev.potenciaNominal() > 0) != esEV)
                    throw gcnew InvalidOperationException("Los motores asignados no corresponden con la arquitectura.");
                if (esICE)
                {
                    auto d = Unica(depositos);
                    partes.deposito = { D(d,"masa_combustible_inicial_kg"), D(d,"pci_mj_kg") * 1e6 };
                    if (partes.caja.marchas.empty() || partes.deposito.inicial > D(d,"capacidad_l") * D(d,"densidad_kg_l")
                        || partes.deposito.inicial >= masa)
                        throw gcnew InvalidOperationException("Verifica las marchas y la masa inicial de combustible.");
                    if (partes.caja.marchas.size() > 1 && (partes.caja.rpmCambio <= ice.rpmMinima()
                        || partes.caja.rpmCambio > ice.rpmMaxima()))
                        throw gcnew InvalidOperationException("Las RPM de cambio estan fuera del rango del motor.");
                }
                if (esEV)
                {
                    auto bateria = Unica(baterias);
                    partes.bateria = { D(bateria,"voltaje_nominal_v"), D(bateria,"capacidad_ah"), D(bateria,"resistencia_interna_ohm"),
                        D(bateria,"corriente_descarga_max_a"), D(bateria,"corriente_carga_max_a"),
                        D(bateria,"soc_inicial"), D(bateria,"soc_minimo"), D(bateria,"soc_maximo") };
                    partes.energia = { 1, partes.bateria.minimo, true };
                }
                if (esEV && esICE)
                {
                    auto estrategia = Unica(estrategias);
                    partes.energia = { D(estrategia,"fraccion_torque_electrico"), D(estrategia,"soc_minimo_asistencia"),
                        Convert::ToBoolean(estrategia["regeneracion_activa"]) };
                }

                String^ variante = "Base";
                if (parametro == 1) { masa *= factor; variante = "Masa"; }
                if (parametro == 2) { partes.aero.cd *= factor; partes.aero.cl *= factor; variante = "Aerodinamica"; }
                if (parametro == 3) { partes.caja.final *= factor; ev.reduccion *= factor; variante = "Reduccion"; }
                if (parametro == 4) variante = "Potencia";
                if (parametro == 5) variante = "Adherencia";
                if (parametro) variante += " x " + factor.ToString("0.00", CultureInfo::InvariantCulture);
                if (masa <= partes.deposito.inicial)
                    throw gcnew InvalidOperationException("La masa modificada debe superar la carga de combustible.");
                std::string nombreNativo = msclr::interop::marshal_as<std::string>(nombre);
                std::unique_ptr<MonoplazaFSAE> vehiculo;
                if (esICE && esEV) vehiculo = std::make_unique<MonoplazaHEV>(configuracion,nombreNativo,masa,piloto,partes,ice,ev);
                else if (esICE) vehiculo = std::make_unique<MonoplazaICE>(configuracion,nombreNativo,masa,piloto,partes,ice);
                else vehiculo = std::make_unique<MonoplazaEV>(configuracion,nombreNativo,masa,piloto,partes,ev);

                Condicion c{ D(k,"densidad_aire_kg_m3"), D(k,"pendiente_rad"), D(k,"viento_frontal_m_s"), D(k,"factor_adherencia") };
                if (std::abs(c.pendiente) >= pi / 2)
                    throw gcnew InvalidOperationException("La pendiente debe estar entre -90 y 90 grados.");
                Ensayo especificacion{ e->IsNull("distancia_m") ? 0 : D(e,"distancia_m"),
                    e->IsNull("radio_curvatura_m") ? 0 : D(e,"radio_curvatura_m"), D(e,"velocidad_inicial_m_s"), paso };
                String^ tipo = Convert::ToString(e["tipo"]);
                String^ version = vuelta ? "APEX Vuelta 1.0" : "APEX 1.0";
                auto formato = CultureInfo::InvariantCulture;
                Resultado r;
                String^ contextoExtra="";
                double pasoTemporal=paso;
                if (vuelta)
                {
                    auto geometria=Leer(cn,tx,"SELECT x_m,y_m,elevacion_m,adherencia,sector FROM puntos_circuito "
                        "WHERE id_circuito=@id ORDER BY punto",id,gcnew array<Object^>{idCircuito});
                    std::vector<CoordenadaPista> puntos;
                    for each(DataRow^ fila in geometria->Rows)
                        puntos.push_back({D(fila,"x_m"),D(fila,"y_m"),D(fila,"elevacion_m"),D(fila,"adherencia"),Convert::ToInt32(fila["sector"])});
                    Circuito circuito(puntos);
                    if (parametro==5) c.adherencia*=factor;
                    SimuladorVuelta simulador;
                    r=simulador.ejecutar(*vehiculo,c,circuito,{paso,lanzada,parametro==4 ? factor : 1});
                    especificacion.velocidadInicial=r.telemetria.muestras().front().velocidad;
                    pasoTemporal=r.final().tiempo/(r.telemetria.muestras().size()-1);
                    contextoExtra=",\"circuito\":"+idCircuito.ToString(formato)+",\"geometria_sha256\":\""+Huella(Json(geometria))+
                        "\",\"paso_m\":"+paso.ToString("R",formato)+",\"salida\":\""+(lanzada ? "LANZADA" : "REPOSO")+"\"";
                }
                else
                {
                    std::unique_ptr<PruebaFSAE> dinamica;
                    if (tipo=="ACELERACION") dinamica=std::make_unique<PruebaAceleracion>();
                    else if (tipo=="FRENADO")
                    {
                        dinamica=std::make_unique<PruebaFrenado>();
                        if (velocidadKmh>0) especificacion.velocidadInicial=velocidadKmh/3.6;
                    }
                    else if (tipo=="SKIDPAD") dinamica=std::make_unique<PruebaSkidpad>();
                    else throw gcnew ArgumentException("Selecciona la vuelta desde Circuito.");
                    r=dinamica->ejecutar(*vehiculo,c,especificacion);
                }
                auto& fin=r.final();
                String^ contexto = "\"prueba\":" + Json(ensayos) + ",\"ambiente\":" + Json(ambiente) +
                    ",\"modelo\":\"" + version + "\"" + contextoExtra;
                String^ efectivo=",\"paso_s\":"+pasoTemporal.ToString("R",formato)+",\"inicio_m_s\":"+
                    especificacion.velocidadInicial.ToString("R",formato);
                if (vuelta) efectivo+=",\"techo_asistencia_ev\":"+r.techoAsistenciaVuelta.ToString("R",formato);
                if (!vuelta)
                {
                    contexto="\"prueba\":" + Json(ensayos) + ",\"ambiente\":" + Json(ambiente) +
                        efectivo + ",\"modelo\":\"" + version + "\"";
                    efectivo="";
                }
                String^ captura = "\"configuracion\":" + Json(central) + ",\"aerodinamica\":" + Json(aero)
                    + ",\"neumaticos\":" + Json(gomas) + ",\"frenos\":" + Json(frenos) + ",\"transmision\":" + Json(caja)
                    + ",\"marchas\":" + Json(marchas) + ",\"motores\":" + Json(motores) + ",\"curvas\":" + Json(curvas)
                    + ",\"bateria\":" + Json(baterias) + ",\"deposito\":" + Json(depositos) + ",\"estrategia\":" + Json(estrategias)
                    + ",\"parametro\":" + parametro.ToString(formato) + ",\"factor\":" + factor.ToString("R", formato);
                String^ instantanea = "{" + captura + "," + contexto + efectivo + ",\"huella_configuracion\":\"" + Huella(captura) + "\"}";
                auto cmd = Comando(cn, tx, "INSERT INTO simulaciones (id_configuracion,id_prueba,id_condicion,paso_temporal_s,"
                    "modelo_version,estado,entradas,contexto,variante) VALUES (@c,@p,@k,@dt,@v,'COMPLETADA',@j,@h,@var)",
                    gcnew array<String^>{"@c","@p","@k","@dt","@v","@j","@h","@var"},
                    gcnew array<Object^>{configuracion,prueba,condicion,pasoTemporal,version,instantanea,Huella(contexto),variante});
                int nueva;
                try { cmd->ExecuteNonQuery(); nueva = Convert::ToInt32(cmd->LastInsertedId); }
                finally { delete cmd; }

                cmd = Comando(cn, tx, "INSERT INTO resultados (id_simulacion,tiempo_total_s,distancia_total_m,"
                    "velocidad_final_m_s,velocidad_maxima_m_s,aceleracion_long_max_m_s2,aceleracion_lat_max_m_s2,"
                    "potencia_maxima_w,combustible_consumido_kg,energia_combustible_j,energia_bateria_neta_j) "
                    "VALUES (@id,@t,@d,@vf,@vm,@ax,@ay,@p,@f,@ef,@eb)",
                    gcnew array<String^>{"@id","@t","@d","@vf","@vm","@ax","@ay","@p","@f","@ef","@eb"},
                    gcnew array<Object^>{nueva,fin.tiempo,fin.distancia,fin.velocidad,r.vmax,r.ax,r.ay,r.potencia,
                    esICE && tipo != "SKIDPAD" ? (Object^)fin.combustible : nullptr,
                    esICE && tipo != "SKIDPAD" ? (Object^)(fin.combustible * partes.deposito.pci) : nullptr,
                    esEV && tipo != "SKIDPAD" ? (Object^)fin.bateriaJ : nullptr});
                try { cmd->ExecuteNonQuery(); }
                finally { delete cmd; }

                int indice = 0, total = static_cast<int>(r.telemetria.muestras().size());
                while (indice < total)
                {
                    auto sql = gcnew StringBuilder("INSERT INTO telemetria (id_simulacion,numero_muestra,tiempo_s,"
                        "distancia_m,velocidad_m_s,aceleracion_x_m_s2,aceleracion_y_m_s2,rpm_ice,rpm_ev,marcha,"
                        "torque_ice_nm,torque_ev_nm,potencia_ice_w,potencia_ev_w,fuerza_traccion_n,fuerza_arrastre_n,"
                        "fuerza_rodadura_n,carga_aerodinamica_n,carga_delantera_n,carga_trasera_n,voltaje_terminal_v,"
                        "corriente_a,soc,combustible_consumido_kg,energia_bateria_neta_j) VALUES ");
                    cmd = gcnew MySqlCommand("", cn, tx);
                    try
                    {
                        int hasta = Math::Min(total, indice + 100);
                        Agregar(cmd,"@id",nueva);
                        bool primera = true;
                        for (; indice < hasta; ++indice)
                        {
                            const auto& m = r.telemetria.muestras()[indice];
                            bool termico = esICE && tipo != "SKIDPAD";
                            bool electrico = esEV && tipo != "SKIDPAD";
                            auto valores = gcnew array<Object^>{indice,m.tiempo,m.distancia,m.velocidad,m.ax,m.ay,
                                termico ? (Object^)m.rpmICE : nullptr, electrico ? (Object^)m.rpmEV : nullptr,
                                m.marcha > 0 ? (Object^)m.marcha : nullptr,termico ? (Object^)m.torqueICE : nullptr,
                                electrico ? (Object^)m.torqueEV : nullptr, termico ? (Object^)m.potenciaICE : nullptr,
                                electrico ? (Object^)m.potenciaEV : nullptr,m.traccion,m.arrastre,m.rodadura,m.aero,m.frente,m.atras,
                                electrico ? (Object^)m.voltaje : nullptr,electrico ? (Object^)m.corriente : nullptr,
                                electrico ? (Object^)m.soc : nullptr,termico ? (Object^)m.combustible : nullptr,
                                electrico ? (Object^)m.bateriaJ : nullptr};
                            if (!primera) sql->Append(",");
                            primera = false;
                            sql->Append("(@id");
                            for (int col = 0; col < valores->Length; ++col)
                            {
                                String^ clave = "@p" + indice.ToString() + "_" + col.ToString();
                                sql->Append(",")->Append(clave);
                                Agregar(cmd, clave, valores[col]);
                            }
                            sql->Append(")");
                        }
                        cmd->CommandText = sql->ToString();
                        cmd->ExecuteNonQuery();
                    }
                    finally { delete cmd; }
                }
                if (vuelta)
                {
                    Insertar(cn,tx,"INSERT INTO vueltas_circuito (id_simulacion,id_circuito,salida,paso_m) VALUES (@s,@c,@m,@d)",
                        gcnew array<String^>{"@s","@c","@m","@d"},
                        gcnew array<Object^>{nueva,idCircuito,lanzada ? "LANZADA" : "REPOSO",paso});
                    GuardarTelemetriaVuelta(cn,tx,nueva,r,esICE,partes.deposito.pci);
                }
                tx->Commit();
                return nueva;
            }
            finally { delete tx; }
        }
        catch (const std::exception& ex)
        {
            throw gcnew InvalidOperationException(gcnew String(ex.what()));
        }
        finally { delete cn; }
    }
}



