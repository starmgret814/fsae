#include "Repositorio.h"

using namespace System::Globalization;
using namespace System::IO;

namespace FSAE
{
    void Repositorio::Insertar(MySqlConnection^ cn, MySqlTransaction^ tx, String^ sql,
        array<String^>^ nombres, array<Object^>^ valores)
    {
        auto cmd=Comando(cn,tx,sql,nombres,valores);
        try { cmd->ExecuteNonQuery(); } finally { delete cmd; }
    }

    bool Repositorio::TieneCircuitos(MySqlConnection^ cn)
    {
        auto tabla=Leer(cn,nullptr,"SELECT COUNT(*) AS n FROM information_schema.tables WHERE table_schema=DATABASE() "
            "AND table_type='BASE TABLE' AND table_name IN ('circuitos','sectores_circuito','puntos_circuito','vueltas_circuito','telemetria_circuito')",nullptr,nullptr);
        return Convert::ToInt32(tabla->Rows[0]["n"])==5;
    }

    bool Repositorio::TieneCircuitos()
    {
        auto cn=origen->Abrir();
        try { return TieneCircuitos(cn); } finally { delete cn; }
    }

    int Repositorio::GuardarCircuito(String^ nombre,String^ origenDato,const Circuito& circuito)
    {
        if (String::IsNullOrWhiteSpace(nombre) || nombre->Length>100)
            throw gcnew ArgumentException("Usa un nombre de circuito de 1 a 100 caracteres.");
        auto cn=origen->Abrir();
        try
        {
            if (!TieneCircuitos(cn)) throw gcnew InvalidOperationException("Aplica circuitos.sql.");
            auto tx=cn->BeginTransaction();
            try
            {
                int id;
                auto cmd=Comando(cn,tx,"INSERT INTO circuitos (nombre,origen,longitud_m) VALUES (@n,@o,@l)",
                    gcnew array<String^>{"@n","@o","@l"},gcnew array<Object^>{nombre,origenDato,circuito.longitud()});
                try { cmd->ExecuteNonQuery(); id=Convert::ToInt32(cmd->LastInsertedId); }
                finally { delete cmd; }
                const auto& puntos=circuito.trayectoria();
                size_t inicio=0;
                for (size_t i=1;i<puntos.size();++i)
                {
                    if (puntos[i].sector==puntos[inicio].sector && i+1<puntos.size()) continue;
                    int sector=puntos[inicio].sector;
                    Insertar(cn,tx,"INSERT INTO sectores_circuito (id_circuito,sector,nombre,inicio_m,fin_m) VALUES (@c,@s,@n,@i,@f)",
                        gcnew array<String^>{"@c","@s","@n","@i","@f"},
                        gcnew array<Object^>{id,sector,"Sector "+sector.ToString(),puntos[inicio].s,puntos[i].s});
                    inicio=i;
                }
                auto nombres=gcnew array<String^>{"@c","@i","@s","@x","@y","@z","@d","@k","@p","@g"};
                cmd=Comando(cn,tx,"INSERT INTO puntos_circuito (id_circuito,punto,sector,x_m,y_m,elevacion_m,"
                    "distancia_m,curvatura_inv_m,pendiente_rad,adherencia) VALUES (@c,@i,@s,@x,@y,@z,@d,@k,@p,@g)",
                    nombres,gcnew array<Object^>{id,(Object^)0,1,0.0,0.0,0.0,0.0,0.0,0.0,1.0});
                try
                {
                    for (int i=0;i<static_cast<int>(puntos.size());++i)
                    {
                        const auto& p=puntos[i];
                        cmd->Parameters["@i"]->Value=i;
                        cmd->Parameters["@s"]->Value=p.sector;
                        cmd->Parameters["@x"]->Value=p.x;
                        cmd->Parameters["@y"]->Value=p.y;
                        cmd->Parameters["@z"]->Value=p.z;
                        cmd->Parameters["@d"]->Value=p.s;
                        cmd->Parameters["@k"]->Value=p.curvatura;
                        cmd->Parameters["@p"]->Value=p.pendiente;
                        cmd->Parameters["@g"]->Value=p.adherencia;
                        cmd->ExecuteNonQuery();
                    }
                }
                finally { delete cmd; }
                tx->Commit();
                return id;
            }
            finally { delete tx; }
        }
        finally { delete cn; }
    }

    int Repositorio::CrearCircuitoIncluido(String^ nombre)
    {
        if (nombre!=L"Mónaco" && nombre!="Interlagos")
            throw gcnew ArgumentException("El trazado no pertenece al catálogo incluido.");
        for each(DataRow^ fila in Circuitos()->Rows)
            if (String::Compare(Convert::ToString(fila["nombre"]),nombre,CultureInfo::InvariantCulture,
                CompareOptions::IgnoreCase | CompareOptions::IgnoreNonSpace)==0)
                return Convert::ToInt32(fila["id"]);
        String^ ruta=Path::Combine(AppDomain::CurrentDomain->BaseDirectory,"circuitos",nombre+".csv");
        if (!File::Exists(ruta)) throw gcnew FileNotFoundException(L"No se encontró el trazado incluido de "+nombre+".",ruta);
        return ImportarCircuito(ruta);
    }

    int Repositorio::ImportarCircuito(String^ ruta)
    {
        if ((gcnew FileInfo(ruta))->Length>1024*1024)
            throw gcnew ArgumentException("El CSV supera 1 MiB.");
        auto filas=File::ReadAllLines(ruta);
        if (!filas->Length) throw gcnew ArgumentException("El CSV esta vacio.");
        String^ cabecera=filas[0]->Trim()->ToLowerInvariant();
        int columnas=cabecera=="x,y" ? 2 : cabecera=="x,y,z,adherencia,sector" ? 5 : 0;
        if (!columnas) throw gcnew ArgumentException("Encabezado esperado: x,y o x,y,z,adherencia,sector.");
        std::vector<CoordenadaPista> coordenadas;
        for (int i=1;i<filas->Length;++i)
        {
            if (String::IsNullOrWhiteSpace(filas[i])) continue;
            auto c=filas[i]->Split(',');
            double x,y,z=0,grip=1;
            int sector=1;
            auto f=CultureInfo::InvariantCulture;
            auto n=NumberStyles::Float;
            if (c->Length!=columnas || !Double::TryParse(c[0],n,f,x) || !Double::TryParse(c[1],n,f,y) ||
                (columnas==5 && (!Double::TryParse(c[2],n,f,z) || !Double::TryParse(c[3],n,f,grip)
                    || !Int32::TryParse(c[4],NumberStyles::Integer,f,sector))))
                throw gcnew ArgumentException("Coordenadas invalidas en la linea "+(i+1).ToString()+". Usa punto decimal.");
            coordenadas.push_back({x,y,z,grip,sector});
            if (coordenadas.size()>4097) throw gcnew ArgumentException("El CSV admite hasta 4097 filas de coordenadas.");
        }
        try { return GuardarCircuito(Path::GetFileNameWithoutExtension(ruta),"CSV",Circuito(coordenadas)); }
        catch(const std::exception& ex) { throw gcnew ArgumentException(gcnew String(ex.what())); }
    }

    void Repositorio::GuardarTelemetriaVuelta(MySqlConnection^ cn,MySqlTransaction^ tx,int simulacion,
        const Resultado& resultado,bool termico,double pci)
    {
        auto cmd=Comando(cn,tx,"INSERT INTO telemetria_circuito (id_simulacion,numero_muestra,sector,x_m,y_m,elevacion_m,"
            "curvatura_inv_m,acelerador,freno,energia_combustible_j) VALUES (@s,@i,@n,@x,@y,@z,@k,@t,@f,@e)",
            gcnew array<String^>{"@s","@i","@n","@x","@y","@z","@k","@t","@f","@e"},
            gcnew array<Object^>{simulacion,(Object^)0,1,0.0,0.0,0.0,0.0,0.0,0.0,0.0});
        try
        {
            int indice=0;
            for (const auto& m:resultado.telemetria.muestras())
            {
                cmd->Parameters["@i"]->Value=indice++;
                cmd->Parameters["@n"]->Value=m.sector;
                cmd->Parameters["@x"]->Value=m.x;
                cmd->Parameters["@y"]->Value=m.y;
                cmd->Parameters["@z"]->Value=m.z;
                cmd->Parameters["@k"]->Value=m.curvatura;
                cmd->Parameters["@t"]->Value=m.acelerador;
                cmd->Parameters["@f"]->Value=m.freno;
                cmd->Parameters["@e"]->Value=termico ? (Object^)(m.combustible*pci) : DBNull::Value;
                cmd->ExecuteNonQuery();
            }
        }
        finally { delete cmd; }
    }

    DataTable^ Repositorio::Circuitos()
    {
        auto cn=origen->Abrir();
        try { return Leer(cn,nullptr,"SELECT id_circuito AS id,nombre,origen,longitud_m FROM circuitos "
            "WHERE LOWER(nombre) NOT IN ('circuito1','circuito apex sierra','formula student · circuito conceptual') ORDER BY id",nullptr,nullptr); }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Trayectoria(int id)
    {
        auto cn=origen->Abrir();
        try { return Leer(cn,nullptr,"SELECT p.*,s.nombre AS nombre_sector FROM puntos_circuito p "
            "JOIN sectores_circuito s USING(id_circuito,sector) WHERE p.id_circuito=@id ORDER BY punto",
            gcnew array<String^>{"@id"},gcnew array<Object^>{id}); }
        finally { delete cn; }
    }

    DataTable^ Repositorio::Vueltas(int circuito)
    {
        auto cn=origen->Abrir();
        try
        {
            return Leer(cn,nullptr,"SELECT v.id_simulacion AS id,v.id_circuito,v.salida,v.paso_m,s.variante,s.id_condicion,s.id_configuracion,"
                "s.entradas->>'$.configuracion[0].tipo' AS tipo,s.entradas->>'$.configuracion[0].vehiculo' AS vehiculo,"
                "s.entradas->>'$.ambiente[0].nombre' AS condicion,r.tiempo_total_s AS tiempo_s,r.distancia_total_m AS distancia_m,"
                "r.velocidad_maxima_m_s*3.6 AS max_kmh,r.energia_bateria_neta_j/3600000 AS bateria_kwh,"
                "r.energia_combustible_j/3600000 AS combustible_kwh "
                "FROM vueltas_circuito v JOIN simulaciones s USING(id_simulacion) JOIN resultados r USING(id_simulacion) "
                "WHERE s.estado='COMPLETADA' AND (@id=0 OR v.id_circuito=@id) ORDER BY v.id_simulacion DESC",
                gcnew array<String^>{"@id"},gcnew array<Object^>{circuito});
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::MuestrasVuelta(int simulacion)
    {
        auto cn=origen->Abrir();
        try
        {
            return Leer(cn,nullptr,"SELECT t.*,p.sector,p.x_m,p.y_m,p.elevacion_m,p.curvatura_inv_m,"
                "t.velocidad_m_s*3.6 AS velocidad_kmh,p.acelerador*100 AS acelerador_pct,p.freno*100 AS freno_pct,"
                "(COALESCE(t.potencia_ice_w,0)+COALESCE(t.potencia_ev_w,0))/1000 AS potencia_kw,"
                "t.energia_bateria_neta_j/3600000 AS bateria_kwh,p.energia_combustible_j/3600000 AS combustible_kwh "
                "FROM telemetria t JOIN telemetria_circuito p USING(id_simulacion,numero_muestra) "
                "WHERE t.id_simulacion=@id ORDER BY t.numero_muestra",gcnew array<String^>{"@id"},gcnew array<Object^>{simulacion});
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::TiemposSector(int simulacion)
    {
        auto cn=origen->Abrir();
        try
        {
            return Leer(cn,nullptr,"SELECT q.sector,q.nombre,q.distancia_m,q.tiempo_s,q.acumulado_s FROM ("
                "SELECT sc.sector,sc.nombre,sc.fin_m-sc.inicio_m AS distancia_m,"
                "MAX(IF(ABS(t.distancia_m-sc.fin_m)<1e-6,t.tiempo_s,NULL)) - "
                "MAX(IF(ABS(t.distancia_m-sc.inicio_m)<1e-6,t.tiempo_s,NULL)) AS tiempo_s,"
                "MAX(IF(ABS(t.distancia_m-sc.fin_m)<1e-6,t.tiempo_s,NULL)) AS acumulado_s "
                "FROM vueltas_circuito v JOIN sectores_circuito sc USING(id_circuito) "
                "JOIN telemetria t ON t.id_simulacion=v.id_simulacion WHERE v.id_simulacion=@id "
                "GROUP BY sc.sector,sc.nombre,sc.inicio_m,sc.fin_m) q ORDER BY q.sector",
                gcnew array<String^>{"@id"},gcnew array<Object^>{simulacion});
        }
        finally { delete cn; }
    }

    DataTable^ Repositorio::ComparablesVuelta(int simulacion)
    {
        auto cn=origen->Abrir();
        try
        {
            return Leer(cn,nullptr,"SELECT s.id_simulacion AS id,s.entradas->>'$.configuracion[0].tipo' AS tipo,"
                "s.entradas->>'$.configuracion[0].vehiculo' AS vehiculo,s.variante,r.tiempo_total_s AS tiempo_s "
                "FROM simulaciones r0 JOIN vueltas_circuito v0 ON v0.id_simulacion=r0.id_simulacion "
                "JOIN simulaciones s ON s.contexto=r0.contexto AND s.estado='COMPLETADA' "
                "JOIN vueltas_circuito v ON v.id_simulacion=s.id_simulacion AND v.id_circuito=v0.id_circuito "
                "JOIN resultados r ON r.id_simulacion=s.id_simulacion "
                "WHERE r0.id_simulacion=@id ORDER BY s.id_simulacion DESC",
                gcnew array<String^>{"@id"},gcnew array<Object^>{simulacion});
        }
        finally { delete cn; }
    }
}
