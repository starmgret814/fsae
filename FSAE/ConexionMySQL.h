#pragma once

#using <System.dll>
#using <System.Data.dll>

using namespace System;
using namespace MySql::Data::MySqlClient;

namespace FSAE
{
    public ref class ConexionMySQL
    {
    private:
        String^ cadenaConexion;

    public:

        // Constructor
        ConexionMySQL(String^ usuario, String^ clave) : ConexionMySQL(usuario, clave, 3306) {}

        ConexionMySQL(String^ usuario, String^ clave, unsigned int puerto)
        {
            MySqlConnectionStringBuilder^ config =
                gcnew MySqlConnectionStringBuilder();

            config->Server = "localhost";
            config->Port = puerto;
            config->Database = "fsae_db";
            config->UserID = usuario;
            config->Password = clave;
            config->ConnectionTimeout = 5;

            cadenaConexion = config->ConnectionString;
        }

        MySqlConnection^ Abrir()
        {
            MySqlConnection^ conexion = gcnew MySqlConnection(cadenaConexion);
            try { conexion->Open(); }
            catch (Exception^) { delete conexion; throw; }
            return conexion;
        }

        // Comprobar conexion
        String^ ProbarConexion(bool% tablasCompletas)
        {
            tablasCompletas = false;

            MySqlConnection^ conexion =
                gcnew MySqlConnection(cadenaConexion);

            try
            {
                conexion->Open();

                tablasCompletas = ValidarTablas(conexion);

                return conexion->ServerVersion;
            }
            finally
            {
                delete conexion;
            }
        }

    private:

        // Comprobar existencia de tablas
        bool ValidarTablas(MySqlConnection^ conexion)
        {
            String^ consulta =
                "SELECT COUNT(*) "
                "FROM information_schema.tables "
                "WHERE table_schema = DATABASE() "
                "AND table_type = 'BASE TABLE' "
                "AND table_name IN ("
                "'monoplazas', "
                "'configuraciones', "
                "'aerodinamica', "
                "'neumaticos', "
                "'frenos', "
                "'motores', "
                "'motores_ice', "
                "'motores_ev', "
                "'curvas_motor', "
                "'configuracion_motores', "
                "'transmisiones', "
                "'marchas', "
                "'baterias', "
                "'combustibles', "
                "'depositos', "
                "'estrategias_hibridas', "
                "'pruebas', "
                "'condiciones_prueba', "
                "'simulaciones', "
                "'telemetria', "
                "'resultados')";

            MySqlCommand^ comando =
                gcnew MySqlCommand(consulta, conexion);

            try
            {
                int cantidad = Convert::ToInt32(
                    comando->ExecuteScalar()
                );

                return cantidad == 21;
            }
            finally
            {
                delete comando;
            }
        }
    };
}
