#include "Repositorio.h"

namespace FSAE
{
    DataTable^ Repositorio::Conteos()
    {
        auto cn=origen->Abrir();
        try
        {
            auto nombres=gcnew List<String^>(gcnew array<String^>{"monoplazas","configuraciones","aerodinamica","neumaticos","frenos",
                "motores","motores_ice","motores_ev","curvas_motor","configuracion_motores","transmisiones","marchas",
                "baterias","combustibles","depositos","estrategias_hibridas","pruebas","condiciones_prueba",
                "simulaciones","telemetria","resultados"});
            if (TieneCircuitos(cn))
                nombres->AddRange(gcnew array<String^>{"circuitos","sectores_circuito","puntos_circuito","vueltas_circuito","telemetria_circuito"});
            auto sql=gcnew System::Text::StringBuilder();
            for each(String^ nombre in nombres)
            {
                if (sql->Length>0) sql->Append(" UNION ALL ");
                sql->Append("SELECT '")->Append(nombre)->Append("' AS tabla,COUNT(*) AS registros FROM ")->Append(nombre);
            }
            return Leer(cn,nullptr,sql->ToString(),nullptr,nullptr);
        }
        finally { delete cn; }
    }

    DataSet^ Repositorio::DetalleTecnico(int id)
    {
        auto cn=origen->Abrir();
        try
        {
            auto detalle=gcnew DataSet();
            auto titulos=gcnew array<String^>{"Motores","Transmisión","Almacenamiento","Aerodinámica","Chasis y rodadura"};
            auto consultas=gcnew array<String^>{
                "SELECT m.nombre AS Motor,m.tipo AS Tipo,m.potencia_max_kw AS 'Potencia (kW)',"
                "m.masa_kg AS 'Masa (kg)',m.rpm_min AS 'RPM mín.',m.rpm_max AS 'RPM máx.',"
                "motores_ice.eficiencia_termica AS 'Eficiencia térmica',motores_ice.cilindrada_cm3 AS 'Cilindrada (cm³)',"
                "motores_ev.corriente_max_a AS 'Corriente (A)',motores_ev.eficiencia_motor AS 'Eficiencia eléctrica',"
                "motores_ev.eficiencia_inversor AS 'Eficiencia inversor',"
                "motores_ev.potencia_regenerativa_max_kw AS 'Regenerativa (kW)' FROM configuracion_motores cm "
                "JOIN motores m USING(id_motor) LEFT JOIN motores_ice USING(id_motor) LEFT JOIN motores_ev USING(id_motor) "
                "WHERE cm.id_configuracion=@id ORDER BY m.tipo",
                "SELECT c.traccion AS 'Tracción',t.relacion_final AS 'Grupo final',t.eficiencia_mecanica AS 'Eficiencia',"
                "t.rpm_cambio AS 'RPM cambio',t.tiempo_cambio_s AS 'Cambio (s)',"
                "(SELECT GROUP_CONCAT(m.relacion ORDER BY m.numero_marcha SEPARATOR ' / ') FROM marchas m "
                "WHERE m.id_transmision=t.id_transmision) AS 'Relaciones de marcha',cm.relacion_fija AS 'Reducción EV' "
                "FROM transmisiones t JOIN configuraciones c USING(id_configuracion) "
                "LEFT JOIN configuracion_motores cm ON cm.id_configuracion=c.id_configuracion AND cm.tipo='EV' WHERE c.id_configuracion=@id",
                "SELECT b.voltaje_nominal_v AS 'Batería (V)',b.capacidad_ah AS 'Capacidad (Ah)',"
                "b.voltaje_nominal_v*b.capacidad_ah/1000 AS 'Capacidad (kWh)',b.soc_inicial*100 AS 'SOC inicial (%)',"
                "b.soc_minimo*100 AS 'SOC mínimo (%)',b.corriente_descarga_max_a AS 'Descarga (A)',"
                "b.corriente_carga_max_a AS 'Carga (A)',co.nombre AS Combustible,d.capacidad_l AS 'Depósito (L)',"
                "d.masa_combustible_inicial_kg AS 'Combustible inicial (kg)',h.fraccion_torque_electrico*100 AS 'Torque EV asignado (%)' "
                "FROM configuraciones c LEFT JOIN baterias b USING(id_configuracion) LEFT JOIN depositos d USING(id_configuracion) "
                "LEFT JOIN combustibles co ON co.id_combustible=d.id_combustible LEFT JOIN estrategias_hibridas h USING(id_configuracion) "
                "WHERE c.id_configuracion=@id",
                "SELECT area_frontal_m2 AS 'Área frontal (m²)',coef_arrastre AS Cd,coef_carga_aero AS Cl,"
                "balance_delantero*100 AS 'Balance delantero (%)' FROM aerodinamica WHERE id_configuracion=@id",
                "SELECT masa_vehiculo_kg AS 'Vehículo (kg)',masa_piloto_kg AS 'Piloto (kg)',"
                "distancia_ejes_m AS 'Batalla (m)',altura_cg_m AS 'Altura CG (m)',"
                "distribucion_delantera*100 AS 'Masa delantera (%)',via_delantera_m AS 'Vía delantera (m)',"
                "via_trasera_m AS 'Vía trasera (m)',n.radio_efectivo_m AS 'Radio efectivo (m)',"
                "n.adherencia_longitudinal AS 'Adherencia X',n.adherencia_lateral AS 'Adherencia Y',"
                "n.coef_rodadura AS Rodadura,f.torque_max_total_nm AS 'Frenado (N·m)',f.reparto_delantero*100 AS 'Freno delantero (%)' "
                "FROM configuraciones c JOIN neumaticos n USING(id_configuracion) JOIN frenos f USING(id_configuracion) WHERE c.id_configuracion=@id"
            };
            for (int i=0;i<titulos->Length;++i)
            {
                auto tabla=Leer(cn,nullptr,consultas[i],gcnew array<String^>{"@id"},gcnew array<Object^>{id});
                tabla->TableName=titulos[i];
                detalle->Tables->Add(tabla);
            }
            return detalle;
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::CorridasComparables(int prueba, int condicion, int configuracion, String^ tipo, int referencia)
    {
        auto cn=origen->Abrir();
        try
        {
            if (!TieneTrazabilidad(cn)) return gcnew DataTable();
            return Leer(cn,nullptr,
                "WITH grupo AS (SELECT contexto FROM simulaciones WHERE id_prueba=@p AND id_condicion=@k AND contexto IS NOT NULL "
                "AND ((@ref=0 AND variante='Base') OR id_simulacion=@ref) ORDER BY id_simulacion DESC LIMIT 1), "
                "candidatas AS (SELECT s.id_simulacion AS id,s.variante,s.entradas->>'$.configuracion[0].tipo' AS tipo,"
                "s.entradas->>'$.configuracion[0].vehiculo' AS vehiculo,"
                "ROW_NUMBER() OVER(PARTITION BY s.entradas->>'$.configuracion[0].tipo' "
                "ORDER BY (s.id_simulacion=@ref) DESC,(s.variante='Base') DESC,s.id_simulacion DESC) AS posicion "
                "FROM simulaciones s JOIN grupo g ON g.contexto=s.contexto "
                "WHERE s.estado='COMPLETADA' AND s.id_prueba=@p AND s.id_condicion=@k "
                "AND (@c=0 OR s.id_configuracion=@c) AND (@tipo='' OR s.entradas->>'$.configuracion[0].tipo'=@tipo) "
                "AND (s.variante='Base' OR s.id_simulacion=@ref)) "
                "SELECT id,variante,tipo,vehiculo FROM candidatas WHERE posicion=1 ORDER BY FIELD(tipo,'ICE','EV','HEV')",
                gcnew array<String^>{"@p","@k","@c","@tipo","@ref"},gcnew array<Object^>{prueba,condicion,configuracion,tipo,referencia});
        }
        finally { delete cn; }
    }
}
