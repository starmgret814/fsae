#include "VistaCircuito.h"
#using <System.Core.dll>

using namespace System::Diagnostics;
using namespace System::Globalization;

namespace FSAE
{
    namespace
    {
        double NumeroFila(DataRow^ fila,String^ campo) { return Convert::ToDouble(fila[campo]); }

        int BuscarMuestra(DataTable^ datos,String^ campo,double valor)
        {
            int a=0,b=datos->Rows->Count;
            while (a<b)
            {
                int medio=a+(b-a)/2;
                if (NumeroFila(datos->Rows[medio],campo)<valor) a=medio+1;
                else b=medio;
            }
            return a;
        }

        double Interpolar(DataTable^ datos,String^ x,String^ y,double valor)
        {
            int n=datos->Rows->Count, i=BuscarMuestra(datos,x,valor);
            if (i==0) return NumeroFila(datos->Rows[0],y);
            if (i>=n) return NumeroFila(datos->Rows[n-1],y);
            auto a=datos->Rows[i-1], b=datos->Rows[i];
            double u=NumeroFila(a,x),v=NumeroFila(b,x);
            double ya=NumeroFila(a,y),yb=NumeroFila(b,y);
            return ya+(yb-ya)*(valor-u)/(v-u);
        }
    }

    VistaCircuito::VistaCircuito(Repositorio^ origen,float dpi,int preferida) : datos(origen),escala(dpi)
    {
        Dock=DockStyle::Fill;
        AutoScaleMode=System::Windows::Forms::AutoScaleMode::None;
        BackColor=Tema::Fondo();
        cache=gcnew Dictionary<int,DataTable^>();
        cursor=gcnew CursorGrafico();
        ayuda=gcnew ToolTip();
        ayuda->AutoPopDelay=12000;
        ayuda->InitialDelay=450;
        ayuda->ReshowDelay=150;
        ayuda->ShowAlways=true;
        cursor->Cambiado+=gcnew EventHandler(this,&VistaCircuito::CursorMovido);
        tiempoReal=gcnew Stopwatch();
        reloj=gcnew Timer();
        reloj->Interval=33;
        reloj->Tick+=gcnew EventHandler(this,&VistaCircuito::Avanzar);

        auto marco=gcnew TableLayoutPanel();
        marco->Dock=DockStyle::Fill;
        marco->ColumnCount=1;
        marco->RowCount=5;
        marco->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,100));
        for (int i=0;i<5;++i) marco->RowStyles->Add(gcnew RowStyle(i==3 ? SizeType::Percent : SizeType::AutoSize,100));
        Controls->Add(marco);
        entrada=gcnew FlowLayoutPanel();
        analisis=gcnew FlowLayoutPanel();
        for each(FlowLayoutPanel^ barra in gcnew array<FlowLayoutPanel^>{entrada,analisis})
        {
            barra->Dock=DockStyle::Fill;
            barra->AutoSize=true;
            barra->BackColor=Tema::Superficie();
            barra->Margin=Windows::Forms::Padding(0,0,0,Tema::Px(escala,6));
            barra->Padding=Windows::Forms::Padding(Tema::Px(escala,6),2,2,3);
        }
        marco->Controls->Add(entrada,0,0);
        marco->Controls->Add(analisis,0,1);
        resumen=Rotulo("");
        resumen->Font=Tema::Fuerte;
        resumen->Margin=Windows::Forms::Padding(2,2,0,Tema::Px(escala,6));
        marco->Controls->Add(resumen,0,2);

        auto espacio=gcnew TableLayoutPanel();
        espacio->Dock=DockStyle::Fill;
        espacio->Margin=Windows::Forms::Padding(0);
        espacio->ColumnCount=2;
        espacio->RowCount=2;
        espacio->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,36));
        espacio->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent,64));
        espacio->RowStyles->Add(gcnew RowStyle(SizeType::Percent,60));
        espacio->RowStyles->Add(gcnew RowStyle(SizeType::Percent,40));
        marco->Controls->Add(espacio,0,3);

        int borde=Tema::Px(escala,6);
        mapa=gcnew MapaCircuito();
        mapa->Margin=Windows::Forms::Padding(0,0,borde,borde);
        espacio->Controls->Add(mapa,0,0);
        perfil=gcnew Grafico();
        perfil->Titulo="Perfil de velocidad";
        perfil->Vacio="Selecciona o calcula una vuelta";
        perfil->Margin=Windows::Forms::Padding(0,0,0,borde);
        perfil->Vincular(cursor);
        espacio->Controls->Add(perfil,1,0);
        delta=gcnew Grafico();
        delta->Titulo=L"Delta respecto a la referencia";
        delta->Vacio=L"Requiere una vuelta de referencia";
        delta->Margin=Windows::Forms::Padding(0);
        delta->Vincular(cursor);
        espacio->Controls->Add(delta,1,1);
        sectores=gcnew TablaApex();
        sectores->AccessibleName="Tiempos por sector";
        sectores->AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode::Fill;
        auto tabla=sectores->Contenedor(escala);
        tabla->Margin=Windows::Forms::Padding(0,0,borde,0);
        espacio->Controls->Add(tabla,0,1);
        SectorTabla(gcnew DataTable());
        estado=Rotulo("");
        estado->AccessibleName="Estado de circuito";
        marco->Controls->Add(estado,0,4);

        if (!datos->TieneCircuitos())
        {
            entrada->Visible=false;
            analisis->Visible=false;
            resumen->Text=L"Aplica circuitos.sql para habilitar vueltas e importación de trazados.";
            return;
        }

        preparando=true;
        circuitos=Elegir(entrada,"Circuito",185,nullptr);
        config=Elegir(entrada,L"Configuración",177,nullptr);
        config->DisplayMember="nombre"; config->ValueMember="id"; config->DataSource=datos->Configuraciones();
        ambiente=Elegir(entrada,L"Condición",143,nullptr);
        auto condiciones=datos->Condiciones();
        condiciones->Columns->Add("visible");
        for each(DataRow^ fila in condiciones->Rows)
        {
            String^ nombre=Convert::ToString(fila["nombre"]);
            fila["visible"]=nombre==L"Condiciones de referencia" ? "Referencia" : nombre;
        }
        ambiente->DisplayMember="visible"; ambiente->ValueMember="id"; ambiente->DataSource=condiciones;
        temperatura=Numero(entrada,L"Temp. (°C)",64,-50,80,25);
        densidad=Numero(entrada,L"Densidad (kg/m³)",72,.2,2,1.184);
        pendiente=Numero(entrada,L"Pendiente (°)",68,-30,30,0);
        viento=Numero(entrada,L"Viento (m/s)",65,-100,100,0);
        adherencia=Numero(entrada,"Adherencia",68,.1,3,1);
        salida=Elegir(entrada,"Salida",102,gcnew array<String^>{"Lanzada","Desde reposo"});
        paso=Numero(entrada,"Paso (m)",62,.5,10,2);
        parametro=Elegir(entrada,"Variante",102,gcnew array<String^>{"Base","Masa",L"Aerodinámica",L"Reducción","Potencia","Adherencia"});
        factor=Numero(entrada,"Factor",62,.5,1.5,1);
        Accion(entrada,"Simular vuelta",gcnew EventHandler(this,&VistaCircuito::Simular),true);
        auto importar=Accion(entrada,"Importar CSV",gcnew EventHandler(this,&VistaCircuito::Importar),false);
        ayuda->SetToolTip(importar,L"Carga un trazado propio en metros. CSV: x,y o x,y,z,adherencia,sector; incluye el primer punto al final para cerrar la vuelta.");

        vueltas=Elegir(analisis,"Vuelta",150,nullptr);
        referencia=Elegir(analisis,"Referencia del delta",110,nullptr);
        eje=Elegir(analisis,"Eje X",91,gcnew array<String^>{"Tiempo","Distancia"});
        canal=Elegir(analisis,"Canal",105,gcnew array<String^>{"Velocidad",L"Aceleración X",L"Aceleración lateral",
            "Acelerador","Freno","Potencia","Batería neta","Combustible","SOC"});
        ritmo=Elegir(analisis,L"Ritmo",59,gcnew array<String^>{"0.5x","1x","2x","4x"});
        ritmo->SelectedIndex=1;
        reproducir=Accion(analisis,"Reproducir",gcnew EventHandler(this,&VistaCircuito::Alternar),true);
        auto meta=Accion(analisis,"Meta",gcnew EventHandler(this,&VistaCircuito::Inicio),false);
        meta->Width=Tema::Px(escala,54);
        meta->AccessibleName="Volver al inicio de la vuelta";
        circuitos->SelectedIndexChanged+=gcnew EventHandler(this,&VistaCircuito::CambiarCircuito);
        ambiente->SelectedIndexChanged+=gcnew EventHandler(this,&VistaCircuito::CargarAmbiente);
        vueltas->SelectedIndexChanged+=gcnew EventHandler(this,&VistaCircuito::CambiarVuelta);
        eje->SelectedIndexChanged+=gcnew EventHandler(this,&VistaCircuito::CambiarGrafico);
        canal->SelectedIndexChanged+=gcnew EventHandler(this,&VistaCircuito::CambiarGrafico);
        referencia->SelectedIndexChanged+=gcnew EventHandler(this,&VistaCircuito::CambiarGrafico);
        preparando=false;
        CargarAmbiente(nullptr,nullptr);

        try
        {
            int idPista=0;
            if (preferida>0)
                for each(DataRow^ fila in datos->Vueltas(0)->Rows)
                    if (Convert::ToInt32(fila["id"])==preferida) { idPista=Convert::ToInt32(fila["id_circuito"]); break; }
            CargarCircuitos(idPista,preferida);
        }
        catch(Exception^ error) { MostrarError(error); }
    }

    VistaCircuito::~VistaCircuito()
    {
        if (reloj) { reloj->Stop(); delete reloj; }
        if (ayuda) delete ayuda;
        if (cursor) cursor->Cambiado-=gcnew EventHandler(this,&VistaCircuito::CursorMovido);
    }

    Label^ VistaCircuito::Rotulo(String^ texto)
    {
        auto r=gcnew Label();
        r->AutoSize=true;
        r->ForeColor=Tema::Suave();
        r->Font=Tema::Peque;
        r->Text=texto;
        return r;
    }

    FlowLayoutPanel^ VistaCircuito::Campo(FlowLayoutPanel^ fila,String^ etiqueta)
    {
        auto grupo=gcnew FlowLayoutPanel();
        grupo->AutoSize=true;
        grupo->WrapContents=false;
        grupo->FlowDirection=FlowDirection::TopDown;
        grupo->Margin=Windows::Forms::Padding(2,1,Tema::Px(escala,6),0);
        auto r=Rotulo(etiqueta);
        r->Margin=Windows::Forms::Padding(0,0,0,2);
        grupo->Controls->Add(r);
        fila->Controls->Add(grupo);
        return grupo;
    }

    SelectorApex^ VistaCircuito::Elegir(FlowLayoutPanel^ fila,String^ etiqueta,int ancho,array<String^>^ opciones)
    {
        auto c=gcnew SelectorApex();
        c->AccessibleName=etiqueta;
        c->Width=Tema::Px(escala,ancho);
        c->DropDownWidth=Tema::Px(escala,Math::Max(ancho,240));
        c->ItemHeight=Tema::Px(escala,18);
        c->Margin=Windows::Forms::Padding(0,0,0,2);
        if (opciones) { c->Items->AddRange(opciones); c->SelectedIndex=0; }
        Campo(fila,etiqueta)->Controls->Add(c);
        return c;
    }

    CampoNumero^ VistaCircuito::Numero(FlowLayoutPanel^ fila,String^ etiqueta,int ancho,double inferior,double superior,double inicial)
    {
        auto n=gcnew CampoNumero();
        n->AccessibleName=etiqueta;
        n->Width=Tema::Px(escala,ancho);
        n->Minimum=Decimal(inferior); n->Maximum=Decimal(superior); n->Value=Decimal(inicial);
        n->DecimalPlaces=2;
        n->Increment=Decimal(etiqueta=="Factor" ? .05 : .5);
        n->Margin=Windows::Forms::Padding(0,1,0,2);
        Campo(fila,etiqueta)->Controls->Add(n);
        return n;
    }

    BotonApex^ VistaCircuito::Accion(FlowLayoutPanel^ fila,String^ texto,EventHandler^ accion,bool principal)
    {
        auto b=gcnew BotonApex();
        b->Text=texto; b->Principal=principal;
        b->Size=Drawing::Size(Math::Max(Tema::Px(escala,74),TextRenderer::MeasureText(texto,Tema::Fuerte).Width+Tema::Px(escala,15)),
            Tema::Px(escala,25));
        b->Margin=Windows::Forms::Padding(1,Tema::Px(escala,14),Tema::Px(escala,3),0);
        b->Click+=accion;
        fila->Controls->Add(b);
        return b;
    }

    int VistaCircuito::Id(SelectorApex^ c)
    {
        auto fila=dynamic_cast<DataRowView^>(c->SelectedItem);
        return fila ? Convert::ToInt32(fila["id"]) : 0;
    }

    void VistaCircuito::MostrarError(Exception^ error)
    {
        estado->ForeColor=Tema::Alerta();
        estado->Text=error->Message;
    }

    void VistaCircuito::CargarCircuitos(int preferido,int vuelta)
    {
        preparando=true;
        try
        {
            for each(String^ nombre in gcnew array<String^>{L"Mónaco","Interlagos"})
                datos->CrearCircuitoIncluido(nombre);
            auto lista=datos->Circuitos();
            lista->Columns->Add("visible");
            for each(DataRow^ c in lista->Rows)
                c["visible"]=Convert::ToString(c["origen"])=="CONCEPTUAL" ? "FS · Circuito conceptual" : c["nombre"];
            circuitos->DisplayMember="visible"; circuitos->ValueMember="id"; circuitos->DataSource=lista;
            if (preferido>0) circuitos->SelectedValue=preferido;
            if (circuitos->SelectedIndex<0 && circuitos->Items->Count) circuitos->SelectedIndex=0;
        }
        finally { preparando=false; }
        if (Id(circuitos)>0)
        {
            geometria=datos->Trayectoria(Id(circuitos));
            mapa->Mostrar(geometria,circuitos->Text);
            ListarVueltas(vuelta);
        }
        else
        {
            reproducir->Enabled=false;
            resumen->Text=L"Importa un trazado CSV para empezar.";
        }
    }

    void VistaCircuito::CambiarCircuito(Object^,EventArgs^)
    {
        if (preparando || Id(circuitos)==0) return;
        try
        {
            Pausar();
            geometria=datos->Trayectoria(Id(circuitos));
            mapa->Mostrar(geometria,circuitos->Text);
            ListarVueltas(0);
        }
        catch(Exception^ error) { MostrarError(error); }
    }

    void VistaCircuito::CargarAmbiente(Object^,EventArgs^)
    {
        auto fila=dynamic_cast<DataRowView^>(ambiente ? ambiente->SelectedItem : nullptr);
        if (!fila || !temperatura) return;
        temperatura->Value=Convert::ToDecimal(fila["temperatura_ambiente_c"]);
        densidad->Value=Convert::ToDecimal(fila["densidad_aire_kg_m3"]);
        pendiente->Value=Convert::ToDecimal(fila["pendiente_grados"]);
        viento->Value=Convert::ToDecimal(fila["viento_frontal_m_s"]);
        adherencia->Value=Convert::ToDecimal(fila["factor_adherencia"]);
    }

    void VistaCircuito::ListarVueltas(int preferida)
    {
        preparando=true;
        try
        {
            listaVueltas=datos->Vueltas(Id(circuitos));
            listaVueltas->Columns->Add("etiqueta");
            for each(DataRow^ fila in listaVueltas->Rows)
                fila["etiqueta"]="#"+Convert::ToString(fila["id"])+" · "+Convert::ToString(fila["tipo"])+" · "+
                    NumeroFila(fila,"tiempo_s").ToString("0.000")+" s"+
                    (Convert::ToString(fila["salida"])=="LANZADA" ? "" : " · Reposo");
            vueltas->DisplayMember="etiqueta"; vueltas->ValueMember="id"; vueltas->DataSource=listaVueltas;
            if (preferida>0) vueltas->SelectedValue=preferida;
        }
        finally { preparando=false; }
        CambiarVuelta(nullptr,nullptr);
    }

    void VistaCircuito::CambiarVuelta(Object^,EventArgs^)
    {
        if (preparando) return;
        try { CargarCanales(); }
        catch(Exception^ error) { MostrarError(error); }
    }

    void VistaCircuito::CargarCanales()
    {
        Pausar();
        estado->ForeColor=Tema::Suave();
        idVuelta=Id(vueltas);
        cache->Clear();
        segundo=0;
        actual=idVuelta>0 ? datos->MuestrasVuelta(idVuelta) : nullptr;
        bool conDatos=actual && actual->Rows->Count>1;
        reproducir->Enabled=conDatos;
        preparando=true;
        try
        {
            auto candidatas=conDatos ? datos->ComparablesVuelta(idVuelta) : gcnew DataTable();
            if (!candidatas->Columns->Contains("id")) candidatas->Columns->Add("id",Int32::typeid);
            candidatas->Columns->Add("etiqueta");
            for each(DataRow^ fila in candidatas->Rows)
                fila["etiqueta"]="#"+Convert::ToString(fila["id"])+" · "+Convert::ToString(fila["tipo"])+" · "+Convert::ToString(fila["variante"]);
            referencia->DisplayMember="etiqueta"; referencia->ValueMember="id"; referencia->DataSource=candidatas;
            for each(DataRow^ fila in candidatas->Rows)
                if (Convert::ToInt32(fila["id"])!=idVuelta && Convert::ToString(fila["variante"])=="Base")
                {
                    referencia->SelectedValue=fila["id"];
                    break;
                }
        }
        finally { preparando=false; }
        cursor->Reiniciar();
        if (conDatos)
        {
            auto fila=safe_cast<DataRowView^>(vueltas->SelectedItem);
            tono=Tema::Tipo(Convert::ToString(fila["tipo"]));
            resumen->Text=Convert::ToString(fila["vehiculo"])+"  ·  "+Convert::ToString(fila["salida"])+"  ·  "+
                NumeroFila(fila->Row,"tiempo_s").ToString("0.000")+" s  ·  "+
                NumeroFila(fila->Row,"distancia_m").ToString("0.0")+" m  ·  "+NumeroFila(fila->Row,"max_kmh").ToString("0.0")+
                " km/h máx.  ·  "+Convert::ToString(fila["variante"]);
            cache->Add(idVuelta,actual);
            SectorTabla(datos->TiemposSector(idVuelta));
        }
        else
        {
            resumen->Text=geometria && geometria->Rows->Count ?
                NumeroFila(geometria->Rows[geometria->Rows->Count-1],"distancia_m").ToString("0.0")+" m · Selecciona la configuración y simula una vuelta." :
                L"Selecciona un circuito.";
            estado->Text="";
            SectorTabla(gcnew DataTable());
        }
        DibujarSeries();
        if (conDatos) AplicarSegundo(0);
        else mapa->Marcador(nullptr,Tema::Acento());
    }

    void VistaCircuito::SectorTabla(DataTable^ tiempos)
    {
        sectores->DataSource=tiempos;
        for each(DataGridViewColumn^ columna in sectores->Columns)
        {
            if (columna->Name=="nombre") columna->HeaderText="Sector";
            else if (columna->Name=="tiempo_s") columna->HeaderText="Parcial (s)";
            else if (columna->Name=="acumulado_s") columna->HeaderText="Total (s)";
            else columna->Visible=false;
        }
        sectores->ActualizarBarras();
    }

    void VistaCircuito::CambiarGrafico(Object^ sender,EventArgs^)
    {
        if (preparando) return;
        try
        {
            if (sender==eje)
            {
                double guardar=segundo;
                cursor->Reiniciar();
                DibujarSeries();
                AplicarSegundo(guardar);
            }
            else DibujarSeries();
        }
        catch(Exception^ error) { MostrarError(error); }
    }

    void VistaCircuito::DibujarSeries()
    {
        auto curvas=gcnew List<SerieGrafica^>();
        auto diferencias=gcnew List<SerieGrafica^>();
        bool porDistancia=eje->SelectedIndex==1;
        String^ x=porDistancia ? "distancia_m" : "tiempo_s";
        String^ unidadX=porDistancia ? "Distancia (m)" : "Tiempo (s)";
        perfil->UnidadCursor=delta->UnidadCursor=porDistancia ? "m" : "s";
        auto columnas=gcnew array<String^>{"velocidad_kmh","aceleracion_x_m_s2","aceleracion_y_m_s2","acelerador_pct","freno_pct",
            "potencia_kw","bateria_kwh","combustible_kwh","soc"};
        auto unidades=gcnew array<String^>{"km/h","m/s²","m/s²","%","%","kW","kWh","kWh","%"};
        int k=Math::Max(0,canal->SelectedIndex);
        int ref=Id(referencia);
        if (actual && actual->Rows->Count>1 && ref)
        {
            if (!cache->ContainsKey(ref)) cache->Add(ref,datos->MuestrasVuelta(ref));
            auto base=cache[ref];
            auto representadas=gcnew HashSet<String^>();
            auto seleccion=safe_cast<DataRowView^>(vueltas->SelectedItem);
            String^ tipoActual=Convert::ToString(seleccion["tipo"]);
            auto orden=gcnew List<int>();
            orden->Add(idVuelta);
            representadas->Add(tipoActual);
            auto candidatas=safe_cast<DataTable^>(referencia->DataSource);
            for each(DataRow^ fila in candidatas->Rows)
            {
                String^ tipo=Convert::ToString(fila["tipo"]);
                if (Convert::ToString(fila["variante"])!="Base" || !representadas->Add(tipo)) continue;
                orden->Add(Convert::ToInt32(fila["id"]));
            }
            for each(int id in orden)
            {
                if (!cache->ContainsKey(id)) cache->Add(id,datos->MuestrasVuelta(id));
                String^ tipo=tipoActual;
                if (id!=idVuelta)
                    for each(DataRow^ fila in candidatas->Rows)
                        if (Convert::ToInt32(fila["id"])==id) { tipo=Convert::ToString(fila["tipo"]); break; }
                auto serie=gcnew SerieGrafica(tipo+" #"+id.ToString(),Tema::Tipo(tipo));
                auto dif=gcnew SerieGrafica(tipo+" #"+id.ToString(),Tema::Tipo(tipo));
                for each(DataRow^ muestra in cache[id]->Rows)
                {
                    float abscisa=Convert::ToSingle(muestra[x]);
                    if (!muestra->IsNull(columnas[k]))
                        serie->puntos->Add(PointF(abscisa,Convert::ToSingle(muestra[columnas[k]])*(k==8 ? 100 : 1)));
                    if (base->Rows->Count>1)
                    {
                        double tRef=Interpolar(base,"distancia_m","tiempo_s",NumeroFila(muestra,"distancia_m"));
                        dif->puntos->Add(PointF(abscisa,static_cast<float>(NumeroFila(muestra,"tiempo_s")-tRef)));
                    }
                }
                curvas->Add(serie); diferencias->Add(dif);
            }
        }
        perfil->Titulo=canal->Text;
        perfil->BaseCero=k!=8;
        perfil->Mostrar(curvas,unidadX,unidades[k],nullptr);
        delta->Titulo=ref ? L"Delta de tiempo vs. #"+ref.ToString() : L"Delta respecto a la referencia";
        delta->Mostrar(diferencias,unidadX,"Δ (s)",nullptr);
    }

    void VistaCircuito::CursorMovido(Object^,EventArgs^)
    {
        if (preparando || !actual || actual->Rows->Count==0 || Single::IsNaN(cursor->x)) return;
        String^ x=eje->SelectedIndex==1 ? "distancia_m" : "tiempo_s";
        int n=actual->Rows->Count,i=BuscarMuestra(actual,x,cursor->x);
        if (i>=n) i=n-1;
        if (i>0 && Math::Abs(NumeroFila(actual->Rows[i-1],x)-cursor->x)<Math::Abs(NumeroFila(actual->Rows[i],x)-cursor->x)) --i;
        if (!reproduciendo) segundo=Interpolar(actual,x,"tiempo_s",cursor->x);
        auto muestra=actual->Rows[i];
        mapa->Marcador(muestra,tono);
        estado->ForeColor=Tema::Suave();
        estado->Text=NumeroFila(muestra,"tiempo_s").ToString("0.000")+" s  ·  "+
            NumeroFila(muestra,"distancia_m").ToString("0.0")+" m  ·  S"+Convert::ToString(muestra["sector"])+
            "  ·  "+NumeroFila(muestra,"velocidad_kmh").ToString("0.0")+" km/h  ·  Acelerador "+
            NumeroFila(muestra,"acelerador_pct").ToString("0")+" %  ·  Freno "+NumeroFila(muestra,"freno_pct").ToString("0")+" %";
    }

    void VistaCircuito::AplicarSegundo(double valor)
    {
        if (!actual || actual->Rows->Count==0) return;
        segundo=valor;
        cursor->x=static_cast<float>(eje->SelectedIndex==1 ? Interpolar(actual,"tiempo_s","distancia_m",valor) : valor);
        cursor->Actualizar();
    }

    void VistaCircuito::Pausar()
    {
        reproduciendo=false;
        reloj->Stop();
        tiempoReal->Stop();
        if (reproducir) { reproducir->Text="Reproducir"; reproducir->Invalidate(); }
    }

    void VistaCircuito::Alternar(Object^,EventArgs^)
    {
        if (!actual || actual->Rows->Count<2) return;
        if (reproduciendo) { Pausar(); return; }
        if (segundo>=NumeroFila(actual->Rows[actual->Rows->Count-1],"tiempo_s")) AplicarSegundo(0);
        reproduciendo=true;
        cursor->fijado=true;
        reproducir->Text="Pausar"; reproducir->Invalidate();
        tiempoReal->Restart();
        reloj->Start();
    }

    void VistaCircuito::Inicio(Object^,EventArgs^)
    {
        Pausar();
        cursor->Reiniciar();
        AplicarSegundo(0);
    }

    void VistaCircuito::Avanzar(Object^,EventArgs^)
    {
        if (!reproduciendo || !actual) return;
        auto escalas=gcnew array<double>{.5,1,2,4};
        double destino=segundo+tiempoReal->Elapsed.TotalSeconds*escalas[ritmo->SelectedIndex];
        tiempoReal->Restart();
        double fin=NumeroFila(actual->Rows[actual->Rows->Count-1],"tiempo_s");
        AplicarSegundo(Math::Min(destino,fin));
        if (destino>=fin) Pausar();
    }

    void VistaCircuito::Importar(Object^,EventArgs^)
    {
        if (ocupado) return;
        auto archivo=gcnew OpenFileDialog();
        archivo->Title="Importar trayectoria cerrada";
        archivo->Filter="Trayectoria CSV (*.csv)|*.csv";
        try
        {
            if (archivo->ShowDialog(this)==DialogResult::OK) CargarCircuitos(datos->ImportarCircuito(archivo->FileName),0);
        }
        catch(Exception^ error) { MostrarError(error); }
        finally { delete archivo; }
    }

    void VistaCircuito::Simular(Object^,EventArgs^)
    {
        if (ocupado) return;
        auto s=gcnew SolicitudVuelta();
        s->circuito=Id(circuitos); s->config=Id(config); s->condicion=Id(ambiente);
        if (!(s->circuito && s->config && s->condicion))
        {
            estado->Text=L"Selecciona circuito, configuración y condición.";
            return;
        }
        Pausar();
        s->parametro=parametro->SelectedIndex; s->lanzada=salida->SelectedIndex==0;
        s->paso=Decimal::ToDouble(paso->Value);
        s->temperatura=Decimal::ToDouble(temperatura->Value);
        s->densidad=Decimal::ToDouble(densidad->Value);
        s->pendiente=Decimal::ToDouble(pendiente->Value);
        s->viento=Decimal::ToDouble(viento->Value);
        s->adherencia=Decimal::ToDouble(adherencia->Value);
        s->factor=s->parametro ? Decimal::ToDouble(factor->Value) : 1;
        ocupado=true;
        entrada->Enabled=false;
        estado->ForeColor=Tema::Acento();
        estado->Text=L"Calculando y guardando la vuelta…";
        System::Threading::ThreadPool::QueueUserWorkItem(gcnew System::Threading::WaitCallback(this,&VistaCircuito::Calcular),s);
    }

    void VistaCircuito::Calcular(Object^ solicitud)
    {
        auto s=safe_cast<SolicitudVuelta^>(solicitud);
        try { s->id=datos->EjecutarVueltaAjustada(s->config,s->circuito,s->condicion,s->paso,s->lanzada,s->parametro,s->factor,
            s->temperatura,s->densidad,s->pendiente,s->viento,s->adherencia); }
        catch(Exception^ error) { s->error=error; }
        if (!IsHandleCreated) return;
        try { BeginInvoke(gcnew Action<SolicitudVuelta^>(this,&VistaCircuito::Terminar),gcnew array<Object^>{s}); }
        catch(InvalidOperationException^) { if (IsHandleCreated && !IsDisposed) throw; }
    }

    void VistaCircuito::Terminar(SolicitudVuelta^ s)
    {
        ocupado=false;
        entrada->Enabled=true;
        if (s->error) { MostrarError(s->error); return; }
        try { ListarVueltas(s->id); }
        catch(Exception^ error) { MostrarError(error); }
    }
}
