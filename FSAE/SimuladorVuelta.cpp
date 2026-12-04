#include "Circuito.h"
#include <limits>

namespace FSAE
{
    namespace
    {
        struct Tramo
        {
            double ds, curvatura, pendiente, grip;
        };

        struct Fuerzas
        {
            Muestra muestra;
            double demanda=0, termico=0, electrico=0, traccionMax=0, frenoMax=0, frenoMotriz=0, relacion=1;
        };

        class ModeloVuelta
        {
            const MonoplazaFSAE& auto_;
            const Componentes& p;
            const MotorCombustion* ice;
            const MotorElectrico* ev;
            Condicion ambiente;
            double potencia;
            double masaReferencia;
            double asistencia=1;
            bool margenMasa=false;

        public:
            ModeloVuelta(const MonoplazaFSAE& v, Condicion c, double factor)
                : auto_(v), p(v.getComponentes()), ice(v.combustion()), ev(v.electrico()),
                  ambiente(c), potencia(factor), masaReferencia(v.getMasaTotal()) {}

            bool reducirAsistencia()
            {
                if (!ev || asistencia==0) return false;
                asistencia=ice && asistencia<=.125 ? 0 : asistencia*.5;
                return true;
            }

            double techoAsistencia() const { return asistencia; }

            void activarMargenMasa() { margenMasa=true; }

            double techo(const Tramo& t) const
            {
                double limite=0;
                if (ice)
                    for (size_t i=0;i<p.caja.marchas.size();++i)
                        limite=std::max(limite,ice->rpmMaxima()*rpmARad*p.neumaticos.radio/p.caja.relacion(i));
                if (ev) limite=std::max(limite,ev->rpmMaxima()*rpmARad*p.neumaticos.radio/ev->reduccion);
                double masa=margenMasa ? masaReferencia : masaReferencia-p.deposito.inicial;
                auto lateral=[&](double v)
                {
                    double normal=masa*g*std::cos(t.pendiente)+p.aero.carga(ambiente.densidad,v+ambiente.viento);
                    return masa*v*v*std::abs(t.curvatura)<=normal*p.neumaticos.muY*t.grip;
                };
                if (lateral(limite)) return limite;
                double a=0,b=limite;
                for (int i=0;i<36;++i)
                {
                    double medio=(a+b)/2;
                    if (lateral(medio)) a=medio;
                    else b=medio;
                }
                return a*.9999;
            }

            Fuerzas evaluar(const Tramo& t,double vi,double vf,const Muestra* energia,double combustibleEstimado=0) const
            {
                Fuerzas f;
                auto& m=f.muestra;
                double v=(vi+vf)/2, dt=t.ds/std::max(1e-8,v);
                double masa=masaReferencia-(energia ? energia->combustible : combustibleEstimado);
                double rueda=v/p.neumaticos.radio;
                double eta=p.caja.eficiencia;
                m.ax=(vf*vf-vi*vi)/(2*t.ds);
                m.ay=v*v*t.curvatura;
                m.aero=p.aero.carga(ambiente.densidad,v+ambiente.viento);
                m.arrastre=p.aero.arrastre(ambiente.densidad,v+ambiente.viento);
                double normal=masa*g*std::cos(t.pendiente)+m.aero;
                m.frente=p.chasis.cargaDelantera(masa,t.pendiente,m.ax,m.aero,p.aero.balance);
                m.atras=normal-m.frente;
                m.rodadura=p.neumaticos.crr*normal;
                f.demanda=masa*(m.ax+g*std::sin(t.pendiente))+m.arrastre+m.rodadura;
                double uso=masa*std::abs(m.ay)/(normal*p.neumaticos.muY*t.grip);
                double longitudinal=p.neumaticos.muX*t.grip*std::sqrt(std::max(0.0,1-uso*uso));
                double frenoFrente=std::min(p.frenos.torque/p.neumaticos.radio*p.frenos.reparto,m.frente*longitudinal);
                double frenoAtras=std::min(p.frenos.torque/p.neumaticos.radio*(1-p.frenos.reparto),m.atras*longitudinal);
                f.frenoMax=frenoFrente+frenoAtras;
                f.frenoMotriz=p.chasis.cargaMotriz(frenoFrente,f.frenoMax);
                if (ice)
                {
                    double limite=energia ? p.deposito.energiaDisponible(energia->combustible)*ice->eficiencia/dt :
                        std::numeric_limits<double>::infinity();
                    for (size_t i=0;i<p.caja.marchas.size();++i)
                    {
                        double relacion=p.caja.relacion(i), rpm=rueda*relacion/rpmARad;
                        if (rpm>ice->rpmMaxima() || (i!=0 && rpm<ice->rpmMinima())) continue;
                        rpm=std::max(rpm,ice->rpmMinima());
                        double torque=potencia*ice->torqueDisponible(rpm,limite/potencia);
                        double fuerza=torque*relacion*eta/p.neumaticos.radio;
                        if (!m.marcha || fuerza>f.termico)
                        {
                            f.termico=fuerza;
                            f.relacion=relacion;
                            m.rpmICE=rpm;
                            m.marcha=static_cast<int>(i+1);
                        }
                    }
                }
                if (ev)
                {
                    double rpm=rueda*ev->reduccion/rpmARad;
                    if (rpm<=ev->rpmMaxima() && rpm>=ev->rpmMinima())
                    {
                        m.rpmEV=rpm;
                        double horizonte=energia ? dt : 1e-6;
                        double soc=energia ? energia->soc : p.bateria.maximo;
                        double i=p.bateria.limiteDescarga(soc,p.energia.reserva,ev->corriente,horizonte);
                        if (i>0 && asistencia>0)
                        {
                            double limite=i*p.bateria.terminal(i)*ev->eficiencia;
                            double escala=potencia*asistencia;
                            f.electrico=escala*ev->torqueDisponible(rpm,limite/escala)*ev->reduccion*eta/p.neumaticos.radio;
                        }
                    }
                }
                f.traccionMax=std::min(f.termico+f.electrico,p.chasis.cargaMotriz(m.frente,normal)*longitudinal);
                return f;
            }

            double limitar(const Tramo& t,double fijo,double candidato,bool avance,const Muestra* energia=nullptr) const
            {
                constexpr double tolerancia=.00001;
                auto factible=[&](double otro)
                {
                    auto f=avance ? evaluar(t,fijo,otro,energia) : evaluar(t,otro,fijo,nullptr);
                    auto alcanza=[&](const Fuerzas& limites)
                    {
                        return avance ? limites.demanda<=limites.traccionMax+tolerancia :
                            -limites.demanda<=limites.frenoMax+tolerancia;
                    };
                    if (!alcanza(f)) return false;
                    if (!margenMasa || energia || !ice || p.deposito.inicial<=0) return true;
                    auto vacio=avance ? evaluar(t,fijo,otro,nullptr,p.deposito.inicial) :
                        evaluar(t,otro,fijo,nullptr,p.deposito.inicial);
                    return alcanza(vacio);
                };
                if (factible(candidato)) return candidato;
                if (!factible(0)) return 0;
                double a=0,b=candidato;
                for (int k=0;k<34;++k)
                {
                    double m=(a+b)/2;
                    if (factible(m)) a=m;
                    else b=m;
                }
                return a;
            }

            Muestra inicial(const PuntoPista& p0,double velocidad) const
            {
                Muestra m;
                m.velocidad=velocidad;
                m.x=p0.x; m.y=p0.y; m.z=p0.z; m.curvatura=p0.curvatura; m.sector=p0.sector;
                m.soc=ev ? p.bateria.inicial : 0;
                m.voltaje=ev ? p.bateria.voltaje : 0;
                double masa=auto_.getMasaTotal();
                m.aero=p.aero.carga(ambiente.densidad,velocidad+ambiente.viento);
                m.arrastre=p.aero.arrastre(ambiente.densidad,velocidad+ambiente.viento);
                m.frente=p.chasis.cargaDelantera(masa,p0.pendiente+ambiente.pendiente,0,m.aero,p.aero.balance);
                m.atras=masa*g*std::cos(p0.pendiente+ambiente.pendiente)+m.aero-m.frente;
                m.rodadura=(m.frente+m.atras)*p.neumaticos.crr;
                m.ay=velocidad*velocidad*p0.curvatura;
                return m;
            }

            Muestra integrar(const Tramo& t,const PuntoPista& fin,const Muestra& previo,double vf,Fuerzas f) const
            {
                auto m=f.muestra;
                double v=(previo.velocidad+vf)/2, dt=t.ds/v;
                double eta=p.caja.eficiencia, radio=p.neumaticos.radio;
                double fuerzaEV=0;
                m.traccion=f.demanda;
                if (f.demanda>0)
                {
                    fuerzaEV=p.energia.asignarElectrico(f.demanda,f.termico,f.electrico);
                    m.torqueICE=(f.demanda-fuerzaEV)*radio/(f.relacion*eta);
                    m.acelerador=f.traccionMax>0 ? std::clamp(f.demanda/f.traccionMax,0.0,1.0) : 0;
                }
                else if (f.demanda<0)
                {
                    m.freno=f.frenoMax>0 ? std::clamp(-f.demanda/f.frenoMax,0.0,1.0) : 0;
                    if (ev && p.energia.regeneracion && m.rpmEV>0)
                    {
                        double margen=std::max(0.0,p.bateria.maximo-previo.soc)*p.bateria.capacidad();
                        double i=std::min({p.bateria.carga,ev->corriente,margen/(dt*p.bateria.voltaje)});
                        double regeneracion=std::min(ev->regeneracion,i*p.bateria.terminal(-i)/ev->eficiencia);
                        fuerzaEV=-std::min({f.frenoMotriz*m.freno,regeneracion/(v*eta),
                            ev->torque(m.rpmEV)*ev->reduccion/(radio*eta)});
                    }
                }

                m.combustible=previo.combustible;
                m.bateriaJ=previo.bateriaJ;
                if (ice)
                {
                    m.potenciaICE=m.torqueICE*m.rpmICE*rpmARad;
                    m.combustible+=m.potenciaICE*dt/(ice->eficiencia*p.deposito.pci);
                }
                if (ev)
                {
                    m.torqueEV=fuerzaEV*radio/ev->reduccion*(fuerzaEV>=0 ? 1/eta : eta);
                    m.potenciaEV=m.torqueEV*m.rpmEV*rpmARad;
                    double terminal=m.potenciaEV>=0 ? m.potenciaEV/ev->eficiencia : m.potenciaEV*ev->eficiencia;
                    m.corriente=p.bateria.corrienteParaPotencia(terminal);
                    m.voltaje=p.bateria.terminal(m.corriente);
                    m.bateriaJ+=p.bateria.voltaje*m.corriente*dt;
                    m.soc=p.bateria.inicial-m.bateriaJ/p.bateria.capacidad();
                }
                m.tiempo=previo.tiempo+dt; m.distancia=fin.s; m.velocidad=vf;
                m.x=fin.x; m.y=fin.y; m.z=fin.z; m.curvatura=fin.curvatura; m.sector=fin.sector;
                return m;
            }
        };
    }

    Resultado SimuladorVuelta::ejecutar(const MonoplazaFSAE& v,const Condicion& ambiente,
        const Circuito& circuito,const OpcionesVuelta& opciones) const
    {
        if (!(opciones.potencia>=.5 && opciones.potencia<=1.5) || !(ambiente.adherencia>0) || !(ambiente.densidad>0))
            throw std::invalid_argument("Factores de potencia y ambiente fuera del dominio.");
        auto nodos=circuito.discretizar(opciones.paso);
        size_t n=nodos.size()-1;
        ModeloVuelta modelo(v,ambiente,opciones.potencia);
        std::vector<Tramo> tramos;
        std::vector<double> velocidad(n+1,std::numeric_limits<double>::infinity());
        tramos.reserve(n);
        for (size_t i=0;i<n;++i)
        {
            const auto& a=nodos[i]; const auto& b=nodos[i+1];
            auto mitad=circuito.en((a.s+b.s)/2);
            double ds=b.s-a.s;
            double pendiente=ambiente.pendiente+std::atan2(b.z-a.z,ds);
            if (std::abs(pendiente)>.55) throw std::invalid_argument("Pendiente combinada fuera del dominio de la vuelta.");
            double peor=std::abs(a.curvatura)>std::abs(b.curvatura) ? a.curvatura : b.curvatura;
            if (std::abs(mitad.curvatura)>std::abs(peor)) peor=mitad.curvatura;
            Tramo c{ds,mitad.curvatura,pendiente,ambiente.adherencia*std::min(a.adherencia,mitad.adherencia)};
            tramos.push_back(c);
            c.curvatura=peor;
            double limite=modelo.techo(c);
            velocidad[i]=std::min(velocidad[i],limite);
            velocidad[i+1]=std::min(velocidad[i+1],limite);
        }
        if (!opciones.lanzada) velocidad[0]=0;

        auto cerrar=[&]()
        {
            if (!opciones.lanzada) return 0.0;
            double anterior=std::max(velocidad.front(),velocidad.back());
            velocidad.front()=velocidad.back()=std::min(velocidad.front(),velocidad.back());
            return anterior-velocidad.front();
        };
        cerrar();
        auto envolventeGeometrica=velocidad;
        for (int intento=0;intento<80;++intento)
        {
            // En trazados largos, acota las pasadas por las masas de depósito
            // lleno y vacío cuando los ajustes locales de consumo se acumulan.
            if (intento==12 && v.combustion())
            {
                modelo.activarMargenMasa();
                for (size_t i=0;i<n;++i)
                {
                    auto tramo=tramos[i];
                    for (double k:{nodos[i].curvatura,nodos[i+1].curvatura})
                        if (std::abs(k)>std::abs(tramo.curvatura)) tramo.curvatura=k;
                    double limite=modelo.techo(tramo);
                    envolventeGeometrica[i]=std::min(envolventeGeometrica[i],limite);
                    envolventeGeometrica[i+1]=std::min(envolventeGeometrica[i+1],limite);
                }
                velocidad=envolventeGeometrica;
                cerrar();
            }
            // La envolvente se contrae; los extremos se enlazan solo en la vuelta lanzada.
            bool estable=false;
            for (int iter=0;iter<80;++iter)
            {
                double cambio=0;
                for (size_t i=0;i<n;++i)
                {
                    double nueva=modelo.limitar(tramos[i],velocidad[i],velocidad[i+1],true);
                    cambio=std::max(cambio,velocidad[i+1]-nueva);
                    velocidad[i+1]=nueva;
                }
                cambio=std::max(cambio,cerrar());
                for (size_t i=n;i-->0;)
                {
                    double nueva=modelo.limitar(tramos[i],velocidad[i+1],velocidad[i],false);
                    cambio=std::max(cambio,velocidad[i]-nueva);
                    velocidad[i]=nueva;
                }
                cambio=std::max(cambio,cerrar());
                if (cambio<1e-8) { estable=true; break; }
            }
            if (!estable) throw std::runtime_error("La envolvente no converge con esta discretizacion.");

            Resultado resultado;
            resultado.techoAsistenciaVuelta=modelo.techoAsistencia();
            auto previo=modelo.inicial(nodos.front(),velocidad.front());
            resultado.registrar(previo);
            bool corregir=false;
            for (size_t i=0;i<n;++i)
            {
                double fin=velocidad[i+1];
                if (previo.velocidad+fin<.02) throw std::runtime_error("La energia o adherencia disponible no permite completar la vuelta.");
                auto f=modelo.evaluar(tramos[i],previo.velocidad,fin,&previo);
                if (f.demanda>f.traccionMax+.001)
                {
                    double reducido=modelo.limitar(tramos[i],previo.velocidad,fin,true,&previo);
                    // Recalcula todos los tramos afectados, incluidos el frenado y la meta periodica.
                    if (reducido>fin-1e-9) throw std::runtime_error("No hay solucion energetica para la vuelta.");
                    velocidad[i+1]=reducido;
                    // Si el limite energetico migra al tramo siguiente, reduce la
                    // asistencia de forma global y vuelve a cerrar la envolvente.
                    if ((intento+1)%12==0 && modelo.reducirAsistencia()) velocidad=envolventeGeometrica;
                    cerrar();
                    corregir=true;
                    break;
                }
                if (-f.demanda>f.frenoMax+.001)
                {
                    // Al consumirse combustible cambia la transferencia; el margen se verifica con masa real.
                    if (i==0 && !opciones.lanzada) throw std::runtime_error("Frenado inviable desde la salida.");
                    velocidad[i]*=.999;
                    cerrar();
                    corregir=true;
                    break;
                }
                previo=modelo.integrar(tramos[i],nodos[i+1],previo,fin,f);
                resultado.registrar(previo);
            }
            if (!corregir) return resultado;
        }
        throw std::runtime_error("La vuelta no converge con las restricciones de energia y adherencia.");
    }
}
