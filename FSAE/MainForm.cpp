#include "MainForm.h"

using namespace System::Threading;

namespace FSAE
{
    static Color PanelColor() { return Tema::Superficie(); }
    static Color TextoColor() { return Tema::Texto(); }
    static Color Acento() { return Tema::Acento(); }

    MainForm::MainForm()
    {
        Text = L"APEX — Race Engineering";
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::None;
        auto medidas = CreateGraphics();
        try { escala = medidas->DpiX / 96; }
        finally { delete medidas; }
        auto area = Screen::FromControl(this)->WorkingArea;
        ClientSize = Drawing::Size(Math::Min(area.Width-32,Tema::Px(escala,1230)),Math::Min(area.Height-70,Tema::Px(escala,770)));
        MinimumSize = Drawing::Size(Math::Min(area.Width,Tema::Px(escala,690)),Math::Min(area.Height,Tema::Px(escala,565)));
        StartPosition = FormStartPosition::CenterScreen;
        BackColor = Tema::Fondo();
        ForeColor = Tema::Texto();
        Font = Tema::Normal;
        SuspendLayout();

        auto estructura=gcnew TableLayoutPanel();
        estructura->Dock=DockStyle::Fill;
        estructura->ColumnCount=2;
        estructura->RowCount=2;
        estructura->Margin=Windows::Forms::Padding(0);
        estructura->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Absolute,static_cast<float>(Tema::Px(escala,144))));
        estructura->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
        estructura->RowStyles->Add(gcnew RowStyle(SizeType::Absolute,static_cast<float>(Tema::Px(escala,41))));
        estructura->RowStyles->Add(gcnew RowStyle(SizeType::Percent,100));
        Controls->Add(estructura);

        auto barra=gcnew SuperficieApex();
        barra->Margin=Windows::Forms::Padding(0);
        barra->Padding=Windows::Forms::Padding(Tema::Px(escala,16),1,Tema::Px(escala,14),1);
        auto marca=Texto("APEX");
        marca->Font=Tema::Marca;
        marca->ForeColor=Acento();
        marca->Dock=DockStyle::Left;
        marca->AutoSize=false;
        marca->Width=Tema::Px(escala,70);
        marca->TextAlign=ContentAlignment::MiddleLeft;
        estado=Texto(L"●  MySQL sin conexión");
        estado->TextAlign=ContentAlignment::MiddleRight;
        estado->Dock=DockStyle::Right;
        estado->AutoSize=false;
        estado->Width=Tema::Px(escala,300);
        auto aplicacion=Texto("Race Engineering");
        aplicacion->Dock=DockStyle::Left;
        aplicacion->AutoSize=false;
        aplicacion->Width=Tema::Px(escala,147);
        aplicacion->TextAlign=ContentAlignment::MiddleLeft;
        barra->Controls->Add(aplicacion);
        barra->Controls->Add(marca);
        barra->Controls->Add(estado);
        estructura->Controls->Add(barra,0,0);
        estructura->SetColumnSpan(barra,2);

        menu=gcnew FlowLayoutPanel();
        menu->FlowDirection=FlowDirection::TopDown;
        menu->WrapContents=false;
        menu->Dock=DockStyle::Fill;
        menu->Margin=Windows::Forms::Padding(0);
        menu->Padding=Windows::Forms::Padding(Tema::Px(escala,5),Tema::Px(escala,9),Tema::Px(escala,5),0);
        menu->BackColor=Tema::Superficie();
        estructura->Controls->Add(menu,0,1);
        auto modulos=gcnew array<String^>{"Dashboard","Monoplazas","Simulador",L"Telemetría",
            "Comparador",L"Optimización","Historial","Base de datos","Circuito"};
        for each(int i in gcnew array<int>{8,0,1,2,3,4,5,6,7})
        {
            auto boton=safe_cast<BotonApex^>(Accion(modulos[i],gcnew EventHandler(this,&MainForm::Navegar)));
            boton->Indice=i;
            boton->Tag=i;
            boton->Size=Drawing::Size(Tema::Px(escala,133),Tema::Px(escala,37));
            boton->Margin=Windows::Forms::Padding(0,1,0,1);
            menu->Controls->Add(boton);
        }

        marco=gcnew TableLayoutPanel();
        marco->Dock=DockStyle::Fill;
        marco->Margin=Windows::Forms::Padding(0);
        marco->ColumnCount=1;
        marco->RowCount=4;
        marco->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
        marco->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        marco->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        marco->RowStyles->Add(gcnew RowStyle(SizeType::Percent,100));
        marco->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        marco->Padding=Windows::Forms::Padding(Tema::Px(escala,15),Tema::Px(escala,8),Tema::Px(escala,15),Tema::Px(escala,9));
        estructura->Controls->Add(marco,1,1);

        auto encabezado=gcnew TableLayoutPanel();
        encabezado->ColumnCount=1;
        encabezado->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
        encabezado->RowCount=2;
        encabezado->AutoSize=true;
        encabezado->Dock=DockStyle::Fill;
        encabezado->Margin=Windows::Forms::Padding(0);
        titulo=Texto("");
        titulo->Font=Tema::Titulo;
        titulo->ForeColor=Tema::Texto();
        titulo->Margin=Windows::Forms::Padding(0);
        detalle=Texto("");
        detalle->Margin=Windows::Forms::Padding(0,0,0,Tema::Px(escala,7));
        encabezado->Controls->Add(titulo,0,0);
        encabezado->Controls->Add(detalle,0,1);
        marco->Controls->Add(encabezado,0,0);
        filtros=gcnew FlowLayoutPanel();
        filtros->AutoSize=true;
        filtros->Dock=DockStyle::Fill;
        filtros->BackColor=Tema::Superficie();
        filtros->Padding=Windows::Forms::Padding(Tema::Px(escala,8),Tema::Px(escala,3),Tema::Px(escala,5),Tema::Px(escala,4));
        filtros->Margin=Windows::Forms::Padding(0,0,0,Tema::Px(escala,8));
        marco->Controls->Add(filtros,0,1);
        cuerpo=gcnew Panel();
        cuerpo->Dock=DockStyle::Fill;
        cuerpo->Margin=Windows::Forms::Padding(0);
        marco->Controls->Add(cuerpo,0,2);
        nota=Texto("");
        nota->AccessibleName="Estado del módulo";
        nota->Margin=Windows::Forms::Padding(0,Tema::Px(escala,5),0,0);
        marco->Controls->Add(nota,0,3);
        marco->SizeChanged+=gcnew EventHandler(this,&MainForm::AjustarAncho);

        Abrir(7);
        ResumeLayout(true);
    }

    Label^ MainForm::Texto(String^ texto)
    {
        auto e=gcnew Label();
        e->Text=texto;
        e->AutoSize=true;
        e->Font=Tema::Normal;
        e->ForeColor=Tema::Suave();
        e->Margin=Windows::Forms::Padding(0,1,4,3);
        return e;
    }

    Button^ MainForm::Accion(String^ texto, EventHandler^ evento)
    {
        auto boton=gcnew BotonApex();
        boton->Text=texto;
        boton->AccessibleName=texto;
        boton->Size=Drawing::Size(Math::Max(Tema::Px(escala,82),TextRenderer::MeasureText(texto,Tema::Fuerte).Width+Tema::Px(escala,18)),Tema::Px(escala,31));
        boton->Margin=Windows::Forms::Padding(0,Tema::Px(escala,18),Tema::Px(escala,6),2);
        boton->Click+=evento;
        return boton;
    }

    ComboBox^ MainForm::Opciones(String^ etiqueta, array<String^>^ valores)
    {
        auto grupo=gcnew FlowLayoutPanel();
        grupo->FlowDirection=FlowDirection::TopDown;
        grupo->WrapContents=false;
        grupo->AutoSize=true;
        grupo->Margin=Windows::Forms::Padding(0,0,Tema::Px(escala,7),0);
        auto rotulo=Texto(etiqueta);
        rotulo->Font=Tema::Peque;
        grupo->Controls->Add(rotulo);
        auto combo=gcnew SelectorApex();
        combo->ItemHeight=Tema::Px(escala,19);
        combo->Width=Tema::Px(escala,122);
        combo->DropDownWidth=Tema::Px(escala,180);
        combo->AccessibleName=etiqueta;
        combo->Margin=Windows::Forms::Padding(0,0,0,2);
        if (valores!=nullptr)
        {
            for each(String^ item in valores) combo->Items->Add(item);
            if (combo->Items->Count) combo->SelectedIndex=0;
        }
        grupo->Controls->Add(combo);
        filtros->Controls->Add(grupo);
        return combo;
    }

    ComboBox^ MainForm::Lista(String^ etiqueta, DataTable^ fuente, bool todos)
    {
        auto combo = Opciones(etiqueta, nullptr);
        auto lista = fuente->Copy();
        if (todos)
        {
            for each (DataColumn^ columna in lista->Columns)
                if (columna->ColumnName!="id" && columna->ColumnName!="nombre" && columna->ColumnName!="tipo")
                    columna->AllowDBNull=true;
            auto fila = lista->NewRow();
            fila["id"] = (Object^)0;
            fila["nombre"] = "Todas";
            if (lista->Columns->Contains("tipo")) fila["tipo"] = "";
            lista->Rows->InsertAt(fila, 0);
        }
        combo->DisplayMember = "nombre";
        combo->ValueMember = "id";
        combo->DataSource = lista;
        combo->Width = Tema::Px(escala,etiqueta == L"Configuración" ? 190 : etiqueta == L"Condición" ? 168 : 130);
        combo->DropDownWidth = Tema::Px(escala,280);
        return combo;
    }

    void MainForm::AjustarAncho(Object^, EventArgs^)
    {
        int ancho=Math::Max(180,marco->ClientSize.Width-marco->Padding.Horizontal-8);
        nota->MaximumSize=Drawing::Size(ancho,0);
        detalle->MaximumSize=Drawing::Size(ancho,0);
    }

    NumericUpDown^ MainForm::Numero(String^ etiqueta, double min, double max, double inicial, int decimales, double paso)
    {
        auto grupo=gcnew FlowLayoutPanel();
        grupo->FlowDirection=FlowDirection::TopDown;
        grupo->WrapContents=false;
        grupo->AutoSize=true;
        grupo->Margin=Windows::Forms::Padding(0,0,Tema::Px(escala,7),0);
        auto rotulo=Texto(etiqueta);
        rotulo->Font=Tema::Peque;
        grupo->Controls->Add(rotulo);
        auto numero=gcnew CampoNumero();
        numero->AccessibleName=etiqueta;
        numero->Minimum=Decimal(min);
        numero->Maximum=Decimal(max);
        numero->DecimalPlaces=decimales;
        numero->Value=Decimal(inicial);
        numero->Increment=Decimal(paso);
        numero->Width=Tema::Px(escala,72);
        numero->Margin=Windows::Forms::Padding(0,2,0,2);
        grupo->Controls->Add(numero);
        filtros->Controls->Add(grupo);
        return numero;
    }

    TablaApex^ MainForm::Cuadricula() { return gcnew TablaApex(); }

    int MainForm::Clave(ComboBox^ combo)
    {
        if (combo == nullptr || combo->SelectedValue == nullptr || combo->SelectedIndex < 0) return 0;
        return Convert::ToInt32(combo->SelectedValue);
    }

    void MainForm::Navegar(Object^ sender, EventArgs^)
    {
        if (simulando) return;
        Abrir(Convert::ToInt32(safe_cast<Button^>(sender)->Tag));
    }

    void MainForm::Abrir(int indice)
    {
        if (indice != 7 && datos == nullptr) indice=7;
        preparandoVista=true;
        marco->SuspendLayout();
        try
        {
            pagina=indice;
            AcceptButton=nullptr;
            for (int i=filtros->Controls->Count-1;i>=0;--i) delete filtros->Controls[i];
            for (int i=cuerpo->Controls->Count-1;i>=0;--i) delete cuerpo->Controls[i];
            tabla=tablaAuxiliar=nullptr;
            grafico=graficoSecundario=nullptr;
            resumen=resultadoSimulador=nullptr;
            cboConfig=cboPrueba=cboCondicion=cboTipo=cboVariable=cboParametro=cboSubsistema=nullptr;
            cboReferencia=nullptr;
            numPaso=numInicio=numPorcentaje=nullptr;
            numTemperatura=numDensidad=numPendiente=numViento=numAdherencia=nullptr;
            nota->Text="";
            nota->ForeColor=Tema::Suave();
            filtros->Visible=indice!=8;
            nota->Visible=indice!=8;
            auto botones=menu->Controls;
            for (int i=0;i<botones->Count;++i)
            {
                auto boton=safe_cast<BotonApex^>(botones[i]);
                int modulo=Convert::ToInt32(boton->Tag);
                boton->Enabled=datos!=nullptr || modulo==7;
                boton->Activo=modulo==indice;
                if (boton->Activo) titulo->Text=boton->Text;
                boton->Invalidate();
            }
            auto textos=gcnew array<String^>{L"Ranking por prueba y últimas ejecuciones",L"Configuraciones y curvas recuperadas de MySQL",
                L"Pruebas dinámicas con almacenamiento de resultados",L"Series recuperadas de MySQL",L"Estadísticas bajo un mismo contexto de ensayo",
                L"Base y variantes positiva y negativa para un parámetro",L"Simulaciones completadas",L"MySQL local  /  fsae_db",
                L"Simulación de vuelta, sectores y telemetría sincronizada"};
            detalle->Text=textos[indice];
            if (indice==8)
            {
                cuerpo->Controls->Add(gcnew VistaCircuito(datos,escala,vueltaActual));
                return;
            }
            CrearFiltros();
            PrepararContenido();
        }
        finally
        {
            preparandoVista=false;
            marco->ResumeLayout(true);
        }
        Actualizar();
    }

    void MainForm::CrearFiltros()
    {
        if (pagina==7)
        {
            auto campos=gcnew array<String^>{"Usuario",L"Contraseña"};
            for (int i=0;i<campos->Length;++i)
            {
                auto grupo=gcnew FlowLayoutPanel();
                grupo->FlowDirection=FlowDirection::TopDown;
                grupo->WrapContents=false;
                grupo->AutoSize=true;
                grupo->Margin=Windows::Forms::Padding(0,0,Tema::Px(escala,7),0);
                auto rotulo=Texto(campos[i]);
                rotulo->Font=Tema::Peque;
                grupo->Controls->Add(rotulo);
                auto campo=gcnew TextBox();
                campo->Width=Tema::Px(escala,152);
                campo->AccessibleName=campos[i];
                campo->BorderStyle=System::Windows::Forms::BorderStyle::FixedSingle;
                campo->BackColor=Tema::Elevada();
                campo->ForeColor=Tema::Texto();
                if (i==0) { txtUsuario=campo; campo->Text="root"; }
                else { txtClave=campo; campo->UseSystemPasswordChar=true; }
                grupo->Controls->Add(campo);
                filtros->Controls->Add(grupo);
            }
            numPuerto=Numero("Puerto",1,65535,3306,0,1);
            auto conectar=safe_cast<BotonApex^>(Accion("Conectar",gcnew EventHandler(this,&MainForm::Conectar)));
            conectar->Principal=true;
            filtros->Controls->Add(conectar);
            AcceptButton=conectar;
            if (datos) filtros->Controls->Add(Accion("Actualizar recuento",gcnew EventHandler(this,&MainForm::MostrarBaseDatos)));
            return;
        }

        bool simulador=pagina==2 || pagina==5;
        bool ranking=pagina==0 || pagina==4;
        bool historial=pagina==6;
        if (simulador || ranking || historial || pagina==1)
        {
            cboConfig=Lista(L"Configuración",configuraciones,ranking || historial);
            if (filtroConfiguracion>0 || ranking || historial) cboConfig->SelectedValue=filtroConfiguracion;
        }
        if (simulador || ranking || historial)
        {
            cboPrueba=Lista("Prueba",pruebas,historial);
            cboCondicion=Lista(L"Condición",condiciones,historial);
            if (filtroPrueba>0 || historial) cboPrueba->SelectedValue=filtroPrueba;
            if (filtroCondicion>0 || historial) cboCondicion->SelectedValue=filtroCondicion;
        }
        if (ranking || historial)
        {
            cboTipo=Opciones(L"Propulsión",gcnew array<String^>{"Todas","ICE","EV","HEV"});
            cboTipo->Width=Tema::Px(escala,77);
            cboTipo->SelectedIndex=filtroTipo;
        }
        if (pagina==4)
        {
            auto corridas=datos->Historial(0,0,0,"");
            auto referencias=gcnew DataTable();
            referencias->Columns->Add("id",Int32::typeid);
            referencias->Columns->Add("id_prueba",Int32::typeid);
            referencias->Columns->Add("id_condicion",Int32::typeid);
            referencias->Columns->Add("etiqueta",String::typeid);
            auto automatico=referencias->NewRow();
            automatico["id"]=(Object^)0;
            automatico["etiqueta"]=L"Automático · último contexto base";
            referencias->Rows->Add(automatico);
            for each(DataRow^ fila in corridas->Rows)
            {
                auto referenciaFila=referencias->NewRow();
                referenciaFila["id"]=fila["id"];
                referenciaFila["id_prueba"]=fila["id_prueba"];
                referenciaFila["id_condicion"]=fila["id_condicion"];
                referenciaFila["etiqueta"]="#"+Convert::ToString(fila["id"])+" · "+Convert::ToString(fila["tipo"])+" · "+
                    Convert::ToString(fila["vehiculo"])+" · "+Convert::ToString(fila["prueba"])+" · "+Convert::ToString(fila["variante"]);
                referencias->Rows->Add(referenciaFila);
            }
            cboReferencia=Opciones(L"Corrida de referencia",nullptr);
            cboReferencia->DisplayMember="etiqueta";
            cboReferencia->ValueMember="id";
            cboReferencia->DataSource=referencias;
            cboReferencia->Width=Tema::Px(escala,245);
            cboReferencia->DropDownWidth=Tema::Px(escala,410);
            cboReferencia->SelectedValue=referencia;
            if (cboReferencia->SelectedIndex<0) cboReferencia->SelectedValue=(Object^)0;
            cboReferencia->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::SeleccionarReferencia);
        }
        if (simulador)
        {
            numPaso=Numero("Paso (s)",.001,.100,.010,3,.005);
            numInicio=Numero("Inicio (km/h)",0,300,0,0,5);
            numTemperatura=Numero(L"Temp. (°C)",-50,80,25,2,.5);
            numDensidad=Numero(L"Densidad (kg/m³)",.2,2,1.184,3,.01);
            numPendiente=Numero(L"Pendiente (°)",-89,89,0,2,.25);
            numViento=Numero(L"Viento frontal (m/s)",-100,100,0,1,1);
            numAdherencia=Numero("Adherencia",.1,3,1,2,.05);
            cboPrueba->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::CambiarPrueba);
            cboCondicion->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::CargarAmbiente);
            cboCondicion->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::CambiarEntradas);
            numInicio->ValueChanged+=gcnew EventHandler(this,&MainForm::CambiarEntradas);
            for each(NumericUpDown^ campo in gcnew array<NumericUpDown^>{numTemperatura,numDensidad,numPendiente,numViento,numAdherencia})
                campo->ValueChanged+=gcnew EventHandler(this,&MainForm::CambiarEntradas);
            CambiarPrueba(nullptr,nullptr);
            CargarAmbiente(nullptr,nullptr);
            if (pagina==5)
            {
                cboParametro=Opciones(L"Parámetro",gcnew array<String^>{"Masa del auto",L"Cd y Cl aerodinámicos",L"Reducción motriz"});
                cboParametro->Width=Tema::Px(escala,151);
                numPorcentaje=Numero(L"Variación (%)",1,50,10,0,1);
                numPorcentaje->ValueChanged+=gcnew EventHandler(this,&MainForm::CambiarEntradas);
                cboParametro->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::PedirActualizar);
            }
            auto boton=safe_cast<BotonApex^>(Accion(pagina==2 ? "Simular y guardar" : "Ejecutar barrido",gcnew EventHandler(this,&MainForm::Ejecutar)));
            boton->Principal=true;
            filtros->Controls->Add(boton);
            AcceptButton=boton;
        }
        if (ranking || historial)
            filtros->Controls->Add(Accion("Actualizar",gcnew EventHandler(this,&MainForm::PedirActualizar)));
        if (pagina==1)
        {
            cboVariable=Opciones("Curva principal",gcnew array<String^>{"Torque (N·m)","Potencia (kW)"});
            cboSubsistema=Opciones("Subsistema",gcnew array<String^>{"Motores",L"Transmisión","Almacenamiento",L"Aerodinámica","Chasis y rodadura"});
            cboConfig->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::PedirActualizar);
            cboVariable->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::GraficoActual);
            cboSubsistema->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::MostrarSubsistema);
        }
        if (pagina==3)
        {
            cboVariable=Opciones("Variable",gcnew array<String^>{"Velocidad",L"Aceleración X / Y",L"Tracción y resistencias",
                "Cargas por eje","RPM","Torque","Potencia","SOC","Corriente","Voltaje","Combustible",L"Energía de batería"});
            cboVariable->Width=Tema::Px(escala,166);
            cboVariable->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::GraficoActual);
            auto entradas=Accion(L"Ver parámetros",gcnew EventHandler(this,&MainForm::VerEntradas));
            entradas->Enabled=simulacionActual>0;
            filtros->Controls->Add(entradas);
        }
        if (pagina==4)
        {
            cboVariable=Opciones("Variable",gcnew array<String^>{"Velocidad",L"Aceleración X",L"Aceleración lateral","Potencia neta",L"Distancia"});
            cboVariable->Width=Tema::Px(escala,110);
            cboVariable->SelectedIndexChanged+=gcnew EventHandler(this,&MainForm::CompararCurvas);
            if (referencia>0) filtros->Controls->Add(Accion("Volver a base",gcnew EventHandler(this,&MainForm::RestablecerComparacion)));
        }
        if (pagina==1 || pagina==3 || pagina==4 || pagina==5)
            filtros->Controls->Add(Accion("Restablecer vista",gcnew EventHandler(this,&MainForm::ReiniciarGrafico)));
        if (historial)
            filtros->Controls->Add(Accion("Comparar este contexto",gcnew EventHandler(this,&MainForm::UsarCorrida)));

        for each(ComboBox^ combo in gcnew array<ComboBox^>{cboConfig,cboPrueba,cboCondicion})
            if (combo && combo->SelectedIndex<0 && combo->Items->Count>0) combo->SelectedIndex=0;
    }

    Control^ MainForm::Seccion(String^ nombre, Control^ contenido, Button^ accion)
    {
        auto panel=gcnew TableLayoutPanel();
        panel->Dock=DockStyle::Fill;
        panel->Margin=Windows::Forms::Padding(0);
        panel->RowCount=2;
        panel->ColumnCount=1;
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Absolute,static_cast<float>(Tema::Px(escala,accion ? 29 : 25))));
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Percent,100));
        panel->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
        panel->BackColor=Tema::Superficie();
        auto barra=Texto(nombre);
        barra->AutoSize=false;
        barra->Dock=DockStyle::Fill;
        barra->TextAlign=ContentAlignment::MiddleLeft;
        barra->Font=Tema::Fuerte;
        barra->ForeColor=Tema::Texto();
        barra->Margin=Windows::Forms::Padding(Tema::Px(escala,8),0,0,0);
        barra->AutoEllipsis=true;
        if (accion)
        {
            auto encabezado=gcnew Panel();
            encabezado->Dock=DockStyle::Fill;
            encabezado->Margin=Windows::Forms::Padding(0);
            accion->Dock=DockStyle::Right;
            barra->Padding=Windows::Forms::Padding(Tema::Px(escala,8),0,0,0);
            encabezado->Controls->Add(barra);
            encabezado->Controls->Add(accion);
            panel->Controls->Add(encabezado,0,0);
        }
        else panel->Controls->Add(barra,0,0);
        contenido->Dock=DockStyle::Fill;
        contenido->Margin=Windows::Forms::Padding(0);
        panel->Controls->Add(contenido,0,1);
        return panel;
    }

    void MainForm::PrepararContenido()
    {
        auto vista=gcnew TableLayoutPanel();
        vista->Dock=DockStyle::Fill;
        vista->ColumnCount=1;
        vista->RowCount=2;
        vista->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
        vista->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        vista->RowStyles->Add(gcnew RowStyle(SizeType::Percent,100));
        cuerpo->Controls->Add(vista);

        resumen=gcnew TableLayoutPanel();
        resumen->Dock=DockStyle::Top;
        resumen->Margin=Windows::Forms::Padding(0,0,0,Tema::Px(escala,8));
        resumen->Height=Tema::Px(escala,54);
        vista->Controls->Add(resumen,0,0);

        auto panel=gcnew TableLayoutPanel();
        panel->Dock=DockStyle::Fill;
        panel->Margin=Windows::Forms::Padding(0);
        vista->Controls->Add(panel,0,1);
        panel->ColumnCount=(pagina==0 || pagina==1 || pagina==2 || pagina==5 || pagina==7) ? 2 : 1;
        panel->RowCount=(pagina==2 || pagina==6 || pagina==7) ? 1 : 2;
        float izquierda=pagina==1 ? 55.0f : pagina==2 ? 73.0f : (pagina==5 || pagina==7) ? 51.0f : 62.0f;
        panel->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,panel->ColumnCount==1 ? 100.0f : izquierda));
        if (panel->ColumnCount==2) panel->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100-izquierda));
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Percent,panel->RowCount==1 ? 100.0f : (pagina==0 || pagina==4 || pagina==5) ? 59.0f : 50.0f));
        if (panel->RowCount==2) panel->RowStyles->Add(gcnew RowStyle(SizeType::Percent,(pagina==0 || pagina==4 || pagina==5) ? 41.0f : 50.0f));

        int paso=Tema::Px(escala,8);
        if (panel->RowCount==2)
        {
            grafico=gcnew Grafico();
            grafico->Margin=Windows::Forms::Padding(0,0,panel->ColumnCount==2 ? paso : 0,paso);
            panel->Controls->Add(grafico,0,0);
            if (pagina==5)
            {
                panel->SetColumnSpan(grafico,2);
                grafico->Margin=Windows::Forms::Padding(0,0,0,paso);
            }
        }
        if (pagina==1 || pagina==3)
        {
            graficoSecundario=gcnew Grafico();
            graficoSecundario->Margin=Windows::Forms::Padding(0,0,pagina==1 ? paso : 0,0);
            auto cursor=gcnew CursorGrafico();
            grafico->Vincular(cursor);
            graficoSecundario->Vincular(cursor);
            panel->Controls->Add(graficoSecundario,0,1);
            panel->SizeChanged+=gcnew EventHandler(this,&MainForm::AjustarGraficos);
        }
        if (pagina==3) return;

        tabla=Cuadricula();
        tabla->CellDoubleClick+=gcnew DataGridViewCellEventHandler(this,&MainForm::DobleClic);
        auto titulos=gcnew array<String^>{L"Últimas simulaciones","Ficha por subsistema","Resultados guardados",
            "",L"Ranking de configuraciones","Ejecuciones del estudio","Resultados guardados","Configuraciones y componentes"};
        bool abrir=pagina==0 || pagina==2 || pagina==5 || pagina==6;
        auto principal=Seccion(titulos[pagina],tabla->Contenedor(escala),abrir ?
            Accion(L"Abrir telemetría",gcnew EventHandler(this,&MainForm::AbrirCorrida)) : nullptr);
        if (pagina==1)
        {
            tabla->AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode::Fill;
            tabla->DefaultCellStyle->WrapMode=DataGridViewTriState::True;
            tabla->AutoSizeRowsMode=DataGridViewAutoSizeRowsMode::DisplayedCellsExceptHeaders;
            panel->Controls->Add(principal,1,0);
            panel->SetRowSpan(principal,2);
            return;
        }
        panel->Controls->Add(principal,0,panel->RowCount-1);
        if (pagina==2)
        {
            principal->Margin=Windows::Forms::Padding(0,0,paso,0);
            resultadoSimulador=gcnew TableLayoutPanel();
            resultadoSimulador->Padding=Windows::Forms::Padding(paso);
            resultadoSimulador->ColumnCount=1;
            resultadoSimulador->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
            resultadoSimulador->SizeChanged+=gcnew EventHandler(this,&MainForm::AjustarResultadoSimulador);
            panel->Controls->Add(Seccion("Resultado seleccionado",resultadoSimulador,nullptr),1,0);
            tabla->SelectionChanged+=gcnew EventHandler(this,&MainForm::MostrarResultadoSimulador);
        }
        if (pagina==0)
        {
            panel->SetColumnSpan(principal,2);
            tablaAuxiliar=Cuadricula();
            auto ranking=Seccion("Ranking del ensayo",tablaAuxiliar->Contenedor(escala),nullptr);
            ranking->Margin=Windows::Forms::Padding(0,0,0,paso);
            panel->Controls->Add(ranking,1,0);
        }
        if (pagina==5 || pagina==7)
        {
            principal->Margin=Windows::Forms::Padding(0,0,paso,0);
            tablaAuxiliar=Cuadricula();
            auto auxiliar=Seccion(pagina==5 ? "Ranking del contexto" : "Energía y ensayos",tablaAuxiliar->Contenedor(escala),nullptr);
            panel->Controls->Add(auxiliar,1,panel->RowCount-1);
        }
    }

    void MainForm::AjustarGraficos(Object^ sender, EventArgs^)
    {
        auto panel=safe_cast<TableLayoutPanel^>(sender);
        if (!graficoSecundario || graficoSecundario->Parent!=panel) return;
        bool dos=panel->Height>=Tema::Px(escala,275);
        panel->RowStyles[0]->Height=dos ? 50.0f : 100.0f;
        panel->RowStyles[1]->Height=dos ? 50.0f : 0.0f;
        graficoSecundario->Visible=dos;
    }

    void MainForm::AjustarResultadoSimulador(Object^, EventArgs^)
    {
        if (!resultadoSimulador) return;
        int altura=Math::Min(Tema::Px(escala,56),
            Math::Max(1,(resultadoSimulador->ClientSize.Height-resultadoSimulador->Padding.Vertical)/4));
        for each(RowStyle^ fila in resultadoSimulador->RowStyles) fila->Height=static_cast<float>(altura);
    }

}


namespace FSAE
{
    void MainForm::Error(Exception^ ex)
    {
        auto sql = dynamic_cast<MySqlException^>(ex);
        String^ mensaje = ex->Message;
        if (sql && sql->Number == 1146) mensaje = L"No se encontró el archivo/tabla de datos";
        nota->Text = mensaje;
        nota->ForeColor = Color::LightSalmon;
        if (mensaje == L"No se encontró el archivo/tabla de datos")
            MessageBox::Show(this, mensaje, "APEX", MessageBoxButtons::OK, MessageBoxIcon::Warning);
    }

    void MainForm::Conectar(Object^, EventArgs^)
    {
        try
        {
            auto db = gcnew ConexionMySQL(txtUsuario->Text->Trim(), txtClave->Text, Decimal::ToUInt32(numPuerto->Value));
            txtClave->Clear();
            bool completas;
            String^ version = db->ProbarConexion(completas);
            if (!completas)
            {
                if (datos == nullptr) estado->Text = L"●  Esquema incompleto";
                Error(gcnew InvalidOperationException(L"No se encontró el archivo/tabla de datos"));
                return;
            }
            auto nueva = gcnew Repositorio(db);
            auto nuevasConfig = nueva->Configuraciones();
            auto nuevasPruebas = nueva->Pruebas();
            auto nuevasCondiciones = nueva->Condiciones();
            bool traza = nueva->TieneTrazabilidad();
            bool circuito = nueva->TieneCircuitos();
            versionMySQL = version;
            datos = nueva;
            configuraciones = nuevasConfig;
            pruebas = nuevasPruebas;
            condiciones = nuevasCondiciones;
            filtroPrueba = filtroCondicion = filtroConfiguracion = filtroTipo = simulacionActual = referencia = referenciaEstudio = 0;
            vueltaActual=0;
            corrida = nullptr;
            curvasGuardadas = nullptr;
            estado->Text = L"●  MySQL " + version + (circuito ? "  /  26 tablas" : "  /  21 tablas") +
                (traza ? L"" : L"  /  Para simular, ejecuta trazabilidad.sql");
            estado->ForeColor = Acento();
            Abrir(circuito && traza ? 8 : 0);
        }
        catch (Exception^ ex)
        {
            if (datos == nullptr) estado->Text = L"●  Sin conexión";
            Error(ex);
        }
    }

    void MainForm::PedirActualizar(Object^, EventArgs^) { Actualizar(); }

    void MainForm::ReiniciarGrafico(Object^, EventArgs^)
    {
        if (grafico) grafico->Restablecer();
    }

    void MainForm::DobleClic(Object^ sender, DataGridViewCellEventArgs^ e)
    {
        if (e->RowIndex >= 0) AbrirCorrida(sender,e);
    }

    void MainForm::AbrirCorrida(Object^, EventArgs^)
    {
        if (simulando || (pagina != 0 && pagina != 2 && pagina != 5 && pagina != 6) || tabla == nullptr || tabla->CurrentRow == nullptr) return;
        corrida = safe_cast<DataRowView^>(tabla->CurrentRow->DataBoundItem)->Row;
        simulacionActual = Convert::ToInt32(corrida["id"]);
        if (Convert::ToString(corrida["tipo_prueba"])=="CIRCUITO")
        {
            vueltaActual=simulacionActual;
            Abrir(8);
            return;
        }
        Abrir(3);
    }

    void MainForm::UsarCorrida(Object^, EventArgs^)
    {
        if (tabla == nullptr || tabla->CurrentRow == nullptr) return;
        auto fila = safe_cast<DataRowView^>(tabla->CurrentRow->DataBoundItem)->Row;
        if (Convert::ToString(fila["tipo_prueba"])=="CIRCUITO")
        {
            vueltaActual=Convert::ToInt32(fila["id"]);
            Abrir(8);
            return;
        }
        filtroPrueba = Convert::ToInt32(fila["id_prueba"]);
        filtroCondicion = Convert::ToInt32(fila["id_condicion"]);
        filtroConfiguracion = 0;
        filtroTipo = 0;
        referencia = Convert::ToInt32(fila["id"]);
        Abrir(4);
    }

    void MainForm::SeleccionarReferencia(Object^, EventArgs^)
    {
        referencia=Clave(cboReferencia);
        if (referencia>0)
        {
            auto fila=dynamic_cast<DataRowView^>(cboReferencia->SelectedItem);
            if (fila)
            {
                cboPrueba->SelectedValue=Convert::ToInt32(fila["id_prueba"]);
                cboCondicion->SelectedValue=Convert::ToInt32(fila["id_condicion"]);
                cboConfig->SelectedValue=(Object^)0;
                cboTipo->SelectedIndex=0;
            }
        }
        Actualizar();
    }

    void MainForm::RestablecerComparacion(Object^, EventArgs^)
    {
        referencia = 0;
        Abrir(4);
    }

    void MainForm::VerEntradas(Object^, EventArgs^)
    {
        if (simulacionActual <= 0) return;
        try
        {
            auto ventana = gcnew Form();
            ventana->Text = L"Parámetros de la simulación #" + simulacionActual.ToString();
            ventana->StartPosition = FormStartPosition::CenterParent;
            ventana->ClientSize = Drawing::Size(760,480);
            auto lector = gcnew TextBox();
            lector->ReadOnly = true;
            lector->Multiline = true;
            lector->ScrollBars = ScrollBars::Both;
            lector->Dock = DockStyle::Fill;
            lector->BackColor = PanelColor();
            lector->ForeColor = TextoColor();
            lector->Font = gcnew Drawing::Font("Consolas",10);
            lector->Text = datos->Entradas(simulacionActual)->Replace("], \"", "]," + Environment::NewLine + "\"");
            ventana->Controls->Add(lector);
            try { ventana->ShowDialog(this); }
            finally { delete ventana; }
        }
        catch (Exception^ ex) { Error(ex); }
    }

    void MainForm::CambiarPrueba(Object^, EventArgs^)
    {
        auto fila = dynamic_cast<DataRowView^>(cboPrueba->SelectedItem);
        numInicio->Enabled = fila && Convert::ToString(fila["tipo"]) == "FRENADO";
        CambiarEntradas(nullptr,nullptr);
    }

    void MainForm::Ejecutar(Object^, EventArgs^)
    {
        if (simulando) return;
        auto solicitud = gcnew TrabajoSimulacion();
        solicitud->datos = datos;
        solicitud->configuracion = Clave(cboConfig);
        solicitud->prueba = Clave(cboPrueba);
        solicitud->condicion = Clave(cboCondicion);
        solicitud->paso = Decimal::ToDouble(numPaso->Value);
        solicitud->inicio = numInicio->Enabled ? Decimal::ToDouble(numInicio->Value) : 0;
        solicitud->parametro = pagina == 5 ? cboParametro->SelectedIndex + 1 : 0;
        solicitud->porcentaje = pagina == 5 ? Decimal::ToDouble(numPorcentaje->Value) / 100 : 0;
        solicitud->temperatura=Decimal::ToDouble(numTemperatura->Value);
        solicitud->densidad=Decimal::ToDouble(numDensidad->Value);
        solicitud->pendiente=Decimal::ToDouble(numPendiente->Value);
        solicitud->viento=Decimal::ToDouble(numViento->Value);
        solicitud->adherencia=Decimal::ToDouble(numAdherencia->Value);
        if (solicitud->configuracion == 0 || solicitud->prueba == 0 || solicitud->condicion == 0)
        {
            nota->Text = L"Selecciona una configuración, una prueba y una condición.";
            return;
        }
        filtros->Enabled = false;
        menu->Enabled = false;
        UseWaitCursor = true;
        nota->Text = solicitud->parametro ? "Calculando y guardando el barrido…" : "Calculando y guardando la telemetría…";
        simulando = true;
        ThreadPool::QueueUserWorkItem(gcnew WaitCallback(this, &MainForm::Trabajo), solicitud);
    }

    void MainForm::Trabajo(Object^ estadoTrabajo)
    {
        auto t = safe_cast<TrabajoSimulacion^>(estadoTrabajo);
        try
        {
            t->ultima = t->datos->EjecutarAjustado(t->configuracion,t->prueba,t->condicion,t->paso,t->inicio,0,1,
                t->temperatura,t->densidad,t->pendiente,t->viento,t->adherencia);
            ++t->completadas;
            if (t->parametro)
            {
                t->ultima = t->datos->EjecutarAjustado(t->configuracion,t->prueba,t->condicion,t->paso,t->inicio,t->parametro,1 - t->porcentaje,
                    t->temperatura,t->densidad,t->pendiente,t->viento,t->adherencia);
                ++t->completadas;
                t->ultima = t->datos->EjecutarAjustado(t->configuracion,t->prueba,t->condicion,t->paso,t->inicio,t->parametro,1 + t->porcentaje,
                    t->temperatura,t->densidad,t->pendiente,t->viento,t->adherencia);
                ++t->completadas;
            }
        }
        catch (Exception^ ex) { t->error = ex; }
        if (!IsHandleCreated) return;
        try { BeginInvoke(gcnew Action<TrabajoSimulacion^>(this, &MainForm::Terminar), gcnew array<Object^>{t}); }
        catch (InvalidOperationException^) { if (IsHandleCreated && !IsDisposed) throw; }
    }

    void MainForm::Terminar(TrabajoSimulacion^ t)
    {
        if (IsDisposed || Disposing) return;
        simulando = false;
        UseWaitCursor = false;
        filtros->Enabled = true;
        menu->Enabled = true;
        if (t->ultima > 0)
        {
            if (pagina == 5) referenciaEstudio = t->ultima;
            Actualizar();
            if (tabla->Rows->Count > 0)
            {
                tabla->ClearSelection();
                tabla->CurrentCell = tabla->Rows[0]->Cells["id"];
                tabla->Rows[0]->Selected = true;
            }
        }
        if (t->error)
        {
            Error(t->error);
            if (t->completadas > 0) nota->Text += "  ·  Ejecuciones guardadas: " + t->completadas.ToString();
            return;
        }
        if (pagina == 2) { AbrirCorrida(nullptr,nullptr); return; }
        nota->Text = "Ejecuciones guardadas: " + t->completadas.ToString() + "  ·  Contexto #" + referenciaEstudio.ToString();
    }
}


