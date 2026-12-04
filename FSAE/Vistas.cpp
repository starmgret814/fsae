#include "MainForm.h"
#using <System.Core.dll>

namespace FSAE
{
    static String^ Valor(DataRow^ fila, String^ campo, String^ formato)
    {
        if (!fila || fila->IsNull(campo)) return L"—";
        Object^ valor=fila[campo];
        auto numerico=dynamic_cast<IFormattable^>(valor);
        return numerico ? numerico->ToString(formato,nullptr) : Convert::ToString(valor);
    }

    void MainForm::Indicadores(array<String^>^ etiquetas, array<String^>^ valores, array<Color>^ colores)
    {
        if (!resumen) return;
        resumen->SuspendLayout();
        try
        {
            for (int i=resumen->Controls->Count-1;i>=0;--i) delete resumen->Controls[i];
            resumen->ColumnStyles->Clear();
            resumen->ColumnCount=etiquetas->Length;
            resumen->RowCount=1;
            for (int i=0;i<etiquetas->Length;++i)
            {
                resumen->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100.0f/etiquetas->Length));
                auto indicador=gcnew Indicador(etiquetas[i],valores[i],colores ? colores[i] : Tema::Acento());
                indicador->Margin=Windows::Forms::Padding(0,0,i==etiquetas->Length-1 ? 0 : Tema::Px(escala,6),0);
                resumen->Controls->Add(indicador,i,0);
            }
        }
        finally { resumen->ResumeLayout(true); }
    }

    void MainForm::TablaDatos(DataTable^ fuente, String^ columnas) { VincularTabla(tabla,fuente,columnas); }

    void MainForm::VincularTabla(TablaApex^ destino, DataTable^ fuente, String^ columnas)
    {
        destino->SuspendLayout();
        try
        {
            destino->DataSource=fuente;
            auto definiciones=columnas->Split('|');
            auto visibles=gcnew HashSet<String^>();
            for each(String^ entrada in definiciones) visibles->Add(entrada->Split('=')[0]);
            for each(DataGridViewColumn^ col in destino->Columns) col->Visible=visibles->Contains(col->Name);
            int posicion=0;
            for each(String^ entrada in definiciones)
            {
                auto partes=entrada->Split('=');
                auto col=destino->Columns[partes[0]];
                if (!col) continue;
                col->HeaderText=partes->Length==2 ? partes[1] : partes[0];
                col->DisplayIndex=posicion++;
                if (partes[0]=="fecha") col->DefaultCellStyle->Format="dd/MM HH:mm";
                if (partes[0]=="tipo") col->DefaultCellStyle->Font=Tema::Fuerte;
            }
            auto primera=destino->Columns->GetFirstColumn(DataGridViewElementStates::Visible);
            if (primera && destino->Rows->Count>0 && destino->CurrentRow==nullptr)
                destino->CurrentCell=destino->Rows[0]->Cells[primera->Index];
        }
        finally { destino->ResumeLayout(true); destino->ActualizarBarras(); }
    }

    void MainForm::MostrarBaseDatos(Object^, EventArgs^)
    {
        try
        {
            DataTable^ inventario;
            if (datos) inventario=datos->Conteos();
            else
            {
                inventario=gcnew DataTable();
                inventario->Columns->Add("tabla");
                inventario->Columns->Add("registros",Int64::typeid);
            }
            Int64 total=0;
            for each(DataRow^ fila in inventario->Rows) total+=Convert::ToInt64(fila["registros"]);
            Indicadores(gcnew array<String^>{L"Conexión","MySQL","Tablas verificadas","Registros"},
                gcnew array<String^>{datos ? "Activa" : "Sin conectar",datos ? versionMySQL : L"—",
                    datos ? inventario->Rows->Count.ToString()+(inventario->Rows->Count==26 ? " / 26" : " / 21") : L"—",
                    datos ? total.ToString("N0") : L"—"},nullptr);
            auto configuracion=inventario->Clone();
            auto ensayos=inventario->Clone();
            for (int i=0;i<inventario->Rows->Count;++i)
                (i<11 ? configuracion : ensayos)->ImportRow(inventario->Rows[i]);
            TablaDatos(configuracion,"tabla=Tabla|registros=Registros");
            VincularTabla(tablaAuxiliar,ensayos,"tabla=Tabla|registros=Registros");
            for each(TablaApex^ vista in gcnew array<TablaApex^>{tabla,tablaAuxiliar})
                if (vista->Columns["tabla"]) vista->Columns["tabla"]->AutoSizeMode=DataGridViewAutoSizeColumnMode::Fill;
            nota->Text=datos ? L"Recuento exacto de las tablas de fsae_db." : L"Introduce las credenciales de MySQL para cargar el inventario.";
        }
        catch(Exception^ ex) { Error(ex); }
    }

    void MainForm::CargarAmbiente(Object^, EventArgs^)
    {
        if (!numTemperatura || !cboCondicion) return;
        auto a=dynamic_cast<DataRowView^>(cboCondicion->SelectedItem);
        if (!a) return;
        auto fila=a->Row;
        numTemperatura->Value=Decimal::Round(Convert::ToDecimal(fila["temperatura_ambiente_c"]),2);
        numDensidad->Value=Convert::ToDecimal(fila["densidad_aire_kg_m3"]);
        numPendiente->Value=Convert::ToDecimal(fila["pendiente_grados"]);
        numViento->Value=Convert::ToDecimal(fila["viento_frontal_m_s"]);
        numAdherencia->Value=Convert::ToDecimal(fila["factor_adherencia"]);
    }

    void MainForm::CambiarEntradas(Object^, EventArgs^)
    {
        if (preparandoVista || (pagina!=2 && pagina!=5)) return;
        auto p=dynamic_cast<DataRowView^>(cboPrueba->SelectedItem);
        auto a=dynamic_cast<DataRowView^>(cboCondicion->SelectedItem);
        if (!p || !a) return;
        auto f=p->Row;
        auto ambiente=a->Row;
        String^ objetivo=Valor(f,"distancia_m","0.##")+" m";
        String^ rotulo="Distancia objetivo";
        if (Convert::ToString(f["tipo"])=="FRENADO")
        {
            rotulo="Velocidad de inicio";
            objetivo=(numInicio->Value>0 ? numInicio->Value.ToString("0") : Valor(f,"inicio_kmh","0.#"))+" km/h";
        }
        else if (Convert::ToString(f["tipo"])=="SKIDPAD")
        {
            rotulo="Radio de giro";
            objetivo=Valor(f,"radio_curvatura_m","0.###")+" m";
        }
        String^ cuarta=pagina==5 ? L"Variación del barrido" : L"Viento frontal";
        String^ valores=pagina==5 && numPorcentaje ? L"±"+numPorcentaje->Value.ToString("0")+" %" :
            numViento->Value.ToString("0.#")+" m/s";
        Indicadores(gcnew array<String^>{rotulo,L"Temperatura",L"Densidad del aire",cuarta},
            gcnew array<String^>{objetivo,numTemperatura->Value.ToString("0.#")+" °C",
                numDensidad->Value.ToString("0.###")+" kg/m³",valores},nullptr);
        if (pagina==2)
            nota->Text=L"Ambiente: pendiente "+numPendiente->Value.ToString("0.##")+L"°  ·  adherencia "+
                numAdherencia->Value.ToString("0.##")+L"  ·  Inicio 0 usa la velocidad de MySQL en frenado.";
    }

    void MainForm::MostrarResultadoSimulador(Object^, EventArgs^)
    {
        if (!resultadoSimulador || preparandoVista || !tabla) return;
        auto enlace=tabla->CurrentRow ? dynamic_cast<DataRowView^>(tabla->CurrentRow->DataBoundItem) : nullptr;
        auto fila=enlace ? enlace->Row : nullptr;
        resultadoSimulador->SuspendLayout();
        try
        {
            for (int i=resultadoSimulador->Controls->Count-1;i>=0;--i) delete resultadoSimulador->Controls[i];
            resultadoSimulador->RowStyles->Clear();
            resultadoSimulador->RowCount=4;
            auto etiquetas=gcnew array<String^>{"Duración","Distancia","Velocidad final","Potencia pico"};
            auto valores=gcnew array<String^>{Valor(fila,"tiempo_s","0.000")+" s",Valor(fila,"distancia_m","0.00")+" m",
                Valor(fila,"final_kmh","0.0")+" km/h",Valor(fila,"pico_kw","0.0")+" kW"};
            for (int j=0;j<etiquetas->Length;++j)
            {
                resultadoSimulador->RowStyles->Add(gcnew RowStyle(SizeType::Absolute,static_cast<float>(Tema::Px(escala,56))));
                auto indicador=gcnew Indicador(etiquetas[j],valores[j],Tema::Tipo(Valor(fila,"tipo","")));
                indicador->Margin=Windows::Forms::Padding(0,0,0,Tema::Px(escala,5));
                resultadoSimulador->Controls->Add(indicador,0,j);
            }
        }
        finally { resultadoSimulador->ResumeLayout(true); }
        AjustarResultadoSimulador(nullptr,nullptr);
    }

    void MainForm::Actualizar()
    {
        if (preparandoVista) return;
        if (pagina==7) { MostrarBaseDatos(nullptr,nullptr); return; }
        if (!datos) return;
        try
        {
            if (pagina==1) { Curvas(); return; }
            if (pagina==3) { Telemetria(); return; }
            filtroConfiguracion=Clave(cboConfig);
            filtroPrueba=Clave(cboPrueba);
            filtroCondicion=Clave(cboCondicion);
            if (cboTipo) filtroTipo=cboTipo->SelectedIndex;
            String^ tipo=cboTipo && filtroTipo>0 ? cboTipo->Text : "";
            nota->ForeColor=Tema::Suave();

            if (pagina==0 || pagina==4 || pagina==5)
            {
                int contexto=pagina==4 ? referencia : pagina==5 ? referenciaEstudio : 0;
                auto ranking=datos->Estadisticas(filtroPrueba,filtroCondicion,filtroConfiguracion,tipo,contexto);
                auto mejor=ranking->Rows->Count ? ranking->Rows[0] : nullptr;
                String^ unidad=Valor(mejor,"unidad","");
                String^ resumenMejor=mejor ? Valor(mejor,"promedio","0.000")+" "+unidad : L"—";
                if (pagina==5)
                {
                    MostrarSensibilidad(ranking);
                    CambiarEntradas(nullptr,nullptr);
                    if (tablaAuxiliar)
                        VincularTabla(tablaAuxiliar,ranking,"puesto=Puesto|variante=Variante|promedio=Media ("+unidad+")|diferencia_pct=Δ mejor (%)|pruebas=N");
                }
                else
                {
                    if (pagina==0) MostrarRanking(ranking);
                    else
                    {
                        curvasGuardadas=datos->CorridasComparables(filtroPrueba,filtroCondicion,filtroConfiguracion,tipo,contexto);
                        grafico->Restablecer();
                        CompararCurvas(nullptr,nullptr);
                    }
                    Indicadores(gcnew array<String^>{unidad=="m" ? L"Distancia líder" : L"Tiempo líder","Monoplaza líder",L"Configuraciones",
                        pagina==4 ? "Series comparadas" : "Ensayos comparables"},
                        gcnew array<String^>{resumenMejor,mejor ? Valor(mejor,"vehiculo","") : L"—",ranking->Rows->Count.ToString(),
                            pagina==4 ? curvasGuardadas->Rows->Count.ToString() : mejor ? Convert::ToString(ranking->Compute("SUM(pruebas)","")) : "0"},
                        mejor ? gcnew array<Color>{Tema::Tipo(Valor(mejor,"tipo","")),Tema::Tipo(Valor(mejor,"tipo","")),Tema::Acento(),Tema::Acento()} : nullptr);
                }
                if (pagina==0)
                    VincularTabla(tablaAuxiliar,ranking,"puesto=Pos.|tipo=Tipo|promedio=Media ("+(mejor ? unidad : L"—")+")|diferencia_pct=Δ (%)");
                if (pagina==4)
                {
                    String^ u=mejor ? " ("+unidad+")" : "";
                    TablaDatos(ranking,"puesto=Pos.|tipo=Tipo|vehiculo=Monoplaza|promedio=Media"+u+"|diferencia_pct=Δ mejor (%)"
                        "|energia_kwh=Energía neta (kWh)|configuracion=Configuración|variante=Variante|version=Revisión|pruebas=N|minimo=Mín."+u+
                        "|maximo=Máx."+u+"|desviacion=σ"+u+"|combustible_kg=Combustible (kg)|bateria_kwh=Batería (kWh)");
                    return;
                }
            }

            auto lista=datos->Historial(filtroConfiguracion,pagina==0 ? 0 : filtroPrueba,pagina==0 ? 0 : filtroCondicion,tipo);
            TablaDatos(lista,"id=ID|tipo=Tipo|vehiculo=Monoplaza|prueba=Prueba|tiempo_s=Tiempo (s)|distancia_m=Dist. (m)"
                "|max_kmh=Máx. (km/h)|variante=Variante|condicion=Condición|fecha=Fecha|final_kmh=Final (km/h)"
                "|ax_m_s2=Ax pico (m/s²)|ay_m_s2=Ay pico (m/s²)|pico_kw=Potencia pico (kW)"
                "|combustible_kg=Combustible (kg)|bateria_kwh=Batería (kWh)|neta_kwh=Energía neta (kWh)"
                "|configuracion=Configuración|modelo=Modelo|paso_temporal_s=Paso (s)");
            if (pagina==2) { CambiarEntradas(nullptr,nullptr); MostrarResultadoSimulador(nullptr,nullptr); }
            if (pagina==6)
                Indicadores(gcnew array<String^>{L"Ejecuciones en vista",L"Último ID",L"Última prueba"},
                    gcnew array<String^>{lista->Rows->Count.ToString(),lista->Rows->Count ? "#"+Valor(lista->Rows[0],"id","") : L"—",
                        lista->Rows->Count ? Valor(lista->Rows[0],"prueba","") : L"—"},nullptr);
            if (lista->Rows->Count==0 && (pagina==2 || pagina==6))
                nota->Text=L"Aún no hay simulaciones para esta selección.";
        }
        catch(Exception^ ex) { Error(ex); }
    }

    void MainForm::Curvas()
    {
        int id=Clave(cboConfig);
        if (id==0) return;
        filtroConfiguracion=id;
        muestras=datos->Curvas(id);
        detallesTecnicos=datos->DetalleTecnico(id);
        auto ficha=datos->Ficha(id);
        auto f=ficha->Rows->Count ? ficha->Rows[0] : nullptr;
        String^ tipo=Valor(f,"tipo","");
        Color color=Tema::Tipo(tipo);
        double total=f ? Convert::ToDouble(f["masa_vehiculo_kg"])+Convert::ToDouble(f["masa_piloto_kg"]) : 0;
        Indicadores(gcnew array<String^>{L"Propulsión","Masa con piloto","Potencia instalada","Potencia / masa"},
            gcnew array<String^>{tipo,f ? total.ToString("0.#")+" kg" : L"—",Valor(f,"potencia_kw","0.#")+" kW",Valor(f,"potencia_masa_w_kg","0.#")+" W/kg"},
            gcnew array<Color>{color,color,color,color});
        nota->Text=f ? Valor(f,"monoplaza","")+"  /  "+Valor(f,"configuracion","")+"  ·  "+Valor(f,"origen","") : "";
        grafico->Restablecer();
        MostrarSubsistema(nullptr,nullptr);
        GraficoActual(nullptr,nullptr);
    }

    void MainForm::MostrarSubsistema(Object^, EventArgs^)
    {
        if (preparandoVista || !detallesTecnicos || !cboSubsistema || cboSubsistema->SelectedIndex<0) return;
        auto datosMotor=detallesTecnicos->Tables[cboSubsistema->SelectedIndex];
        auto ficha=gcnew DataTable();
        ficha->Columns->Add("atributo");
        String^ columnas=L"atributo=Parámetro";
        for (int i=0;i<datosMotor->Rows->Count;++i)
        {
            String^ campo="valor"+i.ToString();
            ficha->Columns->Add(campo);
            columnas+="|"+campo+"="+(cboSubsistema->SelectedIndex==0 ? Valor(datosMotor->Rows[i],"Tipo","") : "Valor");
        }
        for each(DataColumn^ columna in datosMotor->Columns)
        {
            if (columna->ColumnName=="Tipo") continue;
            auto fila=ficha->NewRow();
            fila["atributo"]=columna->ColumnName;
            bool tiene=false;
            for (int i=0;i<datosMotor->Rows->Count;++i)
            {
                tiene=tiene || !datosMotor->Rows[i]->IsNull(columna);
                fila[i+1]=Valor(datosMotor->Rows[i],columna->ColumnName,"0.###");
            }
            if (tiene) ficha->Rows->Add(fila);
        }
        TablaDatos(ficha,columnas);
    }

    void MainForm::Telemetria()
    {
        muestras=datos->TelemetriaGuardada(simulacionActual);
        Color color=Tema::Tipo(Valor(corrida,"tipo",""));
        if (corrida)
            detalle->Text=String::Format("#{0}  /  {1}  /  {2}  /  {3}",
                gcnew array<Object^>{simulacionActual,corrida["vehiculo"],corrida["prueba"],corrida["variante"]});
        Indicadores(gcnew array<String^>{"Duración","Distancia","Velocidad máx.","Muestras"},
            gcnew array<String^>{Valor(corrida,"tiempo_s","0.000")+" s",Valor(corrida,"distancia_m","0.00")+" m",
                Valor(corrida,"max_kmh","0.0")+" km/h",corrida ? muestras->Rows->Count.ToString("N0") : L"—"},
            gcnew array<Color>{color,color,color,color});
        nota->Text=corrida ? L"Rueda: zoom   ·   Clic: fijar cursor   ·   Clic derecho o Esc: restablecer" :
            L"Selecciona una ejecución en Historial o ejecuta una prueba.";
        GraficoActual(nullptr,nullptr);
    }

    static List<SerieGrafica^>^ SerieMotor(DataTable^ muestras, bool potencia)
    {
        auto series=gcnew List<SerieGrafica^>();
        auto motores=gcnew Dictionary<String^,SerieGrafica^>();
        for each(DataRow^ fila in muestras->Rows)
        {
            String^ nombre=Convert::ToString(fila["motor"]);
            if (!motores->ContainsKey(nombre))
            {
                auto serie=gcnew SerieGrafica(nombre,Tema::Tipo(Convert::ToString(fila["tipo"])));
                motores->Add(nombre,serie);
                series->Add(serie);
            }
            motores[nombre]->puntos->Add(PointF(Convert::ToSingle(fila["rpm"]),Convert::ToSingle(fila[potencia ? "potencia_kw" : "torque_nm"])));
        }
        return series;
    }

    static void DibujarMotor(Grafico^ grafico, DataTable^ muestras, bool potencia)
    {
        grafico->Titulo=potencia ? "Potencia mecánica" : "Curva de torque";
        grafico->UnidadCursor="rpm";
        grafico->Mostrar(SerieMotor(muestras,potencia),L"Régimen (rpm)",potencia ? "Potencia (kW)" : "Torque (N·m)",nullptr);
    }

    static void DibujarCanal(Grafico^ grafico, DataTable^ muestras, int indice, String^ tipo)
    {
        auto columnas=gcnew array<String^>{"velocidad_kmh=Velocidad","aceleracion_x_m_s2=Ax|aceleracion_y_m_s2=Ay",
            "fuerza_traccion_n=Tracción / frenado|fuerza_arrastre_n=Arrastre|fuerza_rodadura_n=Rodadura",
            "carga_delantera_n=Delante|carga_trasera_n=Detrás|carga_aerodinamica_n=Aerodinámica",
            "rpm_ice=ICE|rpm_ev=EV","torque_ice_nm=ICE|torque_ev_nm=EV","potencia_ice_w=ICE|potencia_ev_w=EV",
            "soc=SOC","corriente_a=Corriente","voltaje_terminal_v=Voltaje","combustible_consumido_kg=Combustible","bateria_kwh=Batería"};
        auto nombres=gcnew array<String^>{"Velocidad",L"Aceleración",L"Fuerzas longitudinales","Cargas por eje",L"Régimen del motor","Torque",
            "Potencia mecánica","Estado de carga","Corriente","Voltaje","Combustible",L"Energía neta"};
        auto unidades=gcnew array<String^>{"km/h","m/s²","N","N","rpm","N·m","kW","%","A","V","kg","kWh"};
        auto series=gcnew List<SerieGrafica^>();
        int numero=0;
        for each(String^ campo in columnas[indice]->Split('|'))
        {
            auto partes=campo->Split('=');
            Color color=partes[1]=="ICE" || partes[1]=="EV" ? Tema::Tipo(partes[1]) :
                numero==1 ? Tema::Acento() : numero==2 ? Tema::Alerta() : Tema::Tipo(tipo);
            auto linea=gcnew SerieGrafica(partes[1],color);
            for each(DataRow^ fila in muestras->Rows)
            {
                if (fila->IsNull(partes[0])) continue;
                float valor=Convert::ToSingle(fila[partes[0]]);
                if (indice==6) valor/=1000;
                if (indice==7) valor*=100;
                linea->puntos->Add(PointF(Convert::ToSingle(fila["tiempo_s"]),valor));
            }
            series->Add(linea);
            ++numero;
        }
        grafico->Titulo=nombres[indice];
        grafico->BaseCero=indice!=7;
        grafico->Mostrar(series,"Tiempo (s)",unidades[indice],nullptr);
    }

    void MainForm::GraficoActual(Object^, EventArgs^)
    {
        if (preparandoVista || !grafico || !cboVariable || !muestras || cboVariable->SelectedIndex<0) return;
        int indice=cboVariable->SelectedIndex;
        if (pagina==1)
        {
            DibujarMotor(grafico,muestras,indice==1);
            DibujarMotor(graficoSecundario,muestras,indice==0);
        }
        if (pagina==3)
        {
            String^ tipo=Valor(corrida,"tipo","");
            DibujarCanal(grafico,muestras,indice,tipo);
            DibujarCanal(graficoSecundario,muestras,indice==0 ? 1 : 0,tipo);
        }
    }

    void MainForm::CompararCurvas(Object^, EventArgs^)
    {
        if (preparandoVista || !grafico || !curvasGuardadas) return;
        try
        {
            int indice=Math::Max(0,cboVariable->SelectedIndex);
            auto canales=gcnew array<String^>{"velocidad_kmh","aceleracion_x_m_s2","aceleracion_y_m_s2","potencia_kw","distancia_m"};
            auto unidades=gcnew array<String^>{"km/h","m/s²","m/s²","kW","m"};
            auto series=gcnew List<SerieGrafica^>();
            for each(DataRow^ fila in curvasGuardadas->Rows)
            {
                String^ tipo=Convert::ToString(fila["tipo"]);
                int id=Convert::ToInt32(fila["id"]);
                auto serie=gcnew SerieGrafica(tipo+" · "+Convert::ToString(fila["vehiculo"])+" · #"+id.ToString(),Tema::Tipo(tipo));
                for each(DataRow^ m in datos->TelemetriaGuardada(id)->Rows)
                    if (!m->IsNull(canales[indice])) serie->puntos->Add(PointF(Convert::ToSingle(m["tiempo_s"]),Convert::ToSingle(m[canales[indice]])));
                series->Add(serie);
            }
            grafico->Titulo="Superposición · "+cboVariable->Text;
            grafico->Vacio=L"Guarda ensayos bajo las mismas condiciones para comparar sus curvas";
            grafico->Mostrar(series,"Tiempo (s)",unidades[indice],nullptr);
            nota->Text=referencia>0 ? L"Referencia: "+cboReferencia->Text+L". Las curvas muestran las corridas del mismo contexto. Rueda: zoom · clic: fijar cursor." :
                L"Automático: último contexto base. Se compara una corrida por propulsión (ICE, EV y HEV) bajo las mismas condiciones. Rueda: zoom · clic: fijar cursor.";
        }
        catch(Exception^ ex) { Error(ex); }
    }

    void MainForm::MostrarSensibilidad(DataTable^ ranking)
    {
        auto prefijos=gcnew array<String^>{"Masa","Aerodinamica","Reduccion"};
        String^ prefijo=prefijos[Math::Max(0,cboParametro->SelectedIndex)]+" x ";
        auto puntos=gcnew SortedDictionary<float,PointF>();
        String^ unidad="s";
        String^ tipo="";
        for each(DataRow^ fila in ranking->Rows)
        {
            String^ variante=Valor(fila,"variante","");
            float factor=1;
            if (variante!="Base" &&
                (!variante->StartsWith(prefijo,StringComparison::Ordinal) ||
                    !Single::TryParse(variante->Substring(prefijo->Length),System::Globalization::NumberStyles::Float,
                        System::Globalization::CultureInfo::InvariantCulture,factor))) continue;
            float delta=static_cast<float>(Math::Round((factor-1)*100,2));
            if (puntos->ContainsKey(delta)) continue;
            tipo=Valor(fila,"tipo","");
            unidad=Valor(fila,"unidad","");
            puntos->Add(delta,PointF(delta,Convert::ToSingle(fila["promedio"])));
        }
        auto curva=gcnew SerieGrafica(cboParametro->Text,Tema::Tipo(tipo));
        if (puntos->Count>1)
            for each(PointF punto in puntos->Values) curva->puntos->Add(punto);
        grafico->Titulo="Sensibilidad · "+cboParametro->Text;
        grafico->Vacio=L"Ejecuta un barrido para visualizar las variantes";
        grafico->UnidadCursor="%";
        grafico->Marcas=true;
        grafico->BaseCero=false;
        auto series=gcnew List<SerieGrafica^>();
        series->Add(curva);
        grafico->Mostrar(series,L"Variación respecto a la base (%)",unidad=="m" ? "Distancia media (m)" : "Tiempo medio (s)",nullptr);
    }

    void MainForm::MostrarRanking(DataTable^ ranking)
    {
        bool frenado = ranking->Rows->Count > 0 && Convert::ToString(ranking->Rows[0]["unidad"]) == "m";
        auto series = gcnew List<SerieGrafica^>();
        auto etiquetas = gcnew List<String^>();
        auto porTipo = gcnew Dictionary<String^,SerieGrafica^>();
        for (int i = 0; i < Math::Min(ranking->Rows->Count, 8); ++i)
        {
            auto fila = ranking->Rows[i];
            String^ tipo = Convert::ToString(fila["tipo"]);
            if (!porTipo->ContainsKey(tipo))
            {
                porTipo->Add(tipo,gcnew SerieGrafica(tipo,Grafico::ColorTipo(tipo)));
                series->Add(porTipo[tipo]);
            }
            porTipo[tipo]->puntos->Add(PointF(static_cast<float>(i),Convert::ToSingle(fila["promedio"])));
            String^ variante = Convert::ToString(fila["variante"]);
            etiquetas->Add(variante == "Base" ? tipo + " #" + Convert::ToString(fila["id_configuracion"]) : variante);
        }
        grafico->Titulo="Rendimiento comparado";
        grafico->Mostrar(series, "Configuración", frenado ? "Distancia media (m)" : "Tiempo medio (s)", etiquetas->ToArray());
        if (ranking->Rows->Count == 0)
            nota->Text = "Aún no hay ejecuciones comparables para esta selección.";
        else
        {
            auto primera = ranking->Rows[0];
            nota->Text = String::Format("Lidera {0}  ·  {1:F3} {2}  ·  {3} configuraciones o variantes",
                gcnew array<Object^>{primera["vehiculo"], primera["promedio"], frenado ? "m" : "s", ranking->Rows->Count});
            if (referencia > 0 && pagina != 0) nota->Text += "  ·  Contexto #" + referencia.ToString();
        }
    }

}
