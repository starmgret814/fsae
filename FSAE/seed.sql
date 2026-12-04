USE fsae_db;

START TRANSACTION;

SET @origen = 'HIPOTETICO';


-- Monoplazas y configuraciones

INSERT INTO monoplazas
(nombre, tipo, temporada, descripcion)
VALUES
('FSAE-ICE-01', 'ICE', 2026,
 'Monoplaza de combustion interna con motor de referencia Yamaha R6'),

('FSAE-EV-01', 'EV', 2026,
 'Monoplaza electrico con motor axial de referencia EMRAX 228'),

('FSAE-HEV-01', 'HEV', 2026,
 'Monoplaza hibrido paralelo con asistencia electrica');

SET @ice = (
    SELECT id_monoplaza FROM monoplazas
    WHERE nombre = 'FSAE-ICE-01'
);

SET @ev = (
    SELECT id_monoplaza FROM monoplazas
    WHERE nombre = 'FSAE-EV-01'
);

SET @hev = (
    SELECT id_monoplaza FROM monoplazas
    WHERE nombre = 'FSAE-HEV-01'
);

INSERT INTO configuraciones (
    id_monoplaza, nombre,
    masa_vehiculo_kg, masa_piloto_kg,
    distancia_ejes_m, via_delantera_m, via_trasera_m,
    altura_cg_m, distribucion_delantera,
    traccion, origen, referencia
)
VALUES
(@ice, 'Configuracion base', 220, 70,
 1.55, 1.20, 1.18, 0.29, 0.45,
 'RWD', @origen, 'Diseno conceptual Formula SAE'),

(@ev, 'Configuracion base', 240, 70,
 1.57, 1.22, 1.20, 0.26, 0.48,
 'RWD', @origen, 'Diseno conceptual Formula SAE Electric'),

(@hev, 'Configuracion base', 255, 70,
 1.60, 1.23, 1.21, 0.28, 0.46,
 'RWD', @origen, 'Diseno conceptual Formula Hybrid');

SET @cice = (
    SELECT id_configuracion FROM configuraciones
    WHERE id_monoplaza = @ice
    AND nombre = 'Configuracion base'
);

SET @cev = (
    SELECT id_configuracion FROM configuraciones
    WHERE id_monoplaza = @ev
    AND nombre = 'Configuracion base'
);

SET @chev = (
    SELECT id_configuracion FROM configuraciones
    WHERE id_monoplaza = @hev
    AND nombre = 'Configuracion base'
);


-- Aerodinamica

INSERT INTO aerodinamica (
    id_configuracion, area_frontal_m2,
    coef_arrastre, coef_carga_aero, balance_delantero
)
VALUES
(@cice, 1.10, 0.90, 1.60, 0.45),
(@cev,  1.10, 0.85, 1.80, 0.48),
(@chev, 1.12, 0.88, 1.70, 0.46);


-- Neumaticos

INSERT INTO neumaticos (
    id_configuracion, radio_efectivo_m,
    ancho_delantero_m, ancho_trasero_m,
    adherencia_longitudinal, adherencia_lateral,
    coef_rodadura,
    presion_delantera_kpa, presion_trasera_kpa
)
VALUES
(@cice, 0.23, 0.18, 0.20, 1.45, 1.55, 0.015, 90, 95),
(@cev,  0.23, 0.18, 0.20, 1.45, 1.55, 0.015, 90, 95),
(@chev, 0.23, 0.18, 0.20, 1.45, 1.55, 0.015, 90, 95);


-- Sistema de frenado

INSERT INTO frenos (
    id_configuracion,
    diametro_disco_delantero_m,
    diametro_disco_trasero_m,
    torque_max_total_nm,
    reparto_delantero
)
VALUES
(@cice, 0.220, 0.200, 1200, 0.60),
(@cev,  0.220, 0.200, 1300, 0.60),
(@chev, 0.230, 0.210, 1400, 0.60);


-- Motores

INSERT INTO motores (
    nombre, tipo, masa_kg,
    potencia_max_kw, rpm_min, rpm_max,
    origen, referencia
)
VALUES
(
    'Yamaha R6 600 - Adaptado', 'ICE',
    58, 65, 1500, 12000, @origen,
    'Modelo de simulacion inspirado en Yamaha YZF-R6'
),
(
    'EMRAX 228 - Adaptado', 'EV',
    22, 80, 0, 10000, @origen,
    'Modelo de simulacion inspirado en EMRAX 228'
),
(
    'EMRAX 188 - Adaptado', 'EV',
    12, 25, 0, 10000, @origen,
    'Modelo de asistencia inspirado en EMRAX 188'
);

SET @mice = (
    SELECT id_motor FROM motores
    WHERE nombre = 'Yamaha R6 600 - Adaptado'
);

SET @mev = (
    SELECT id_motor FROM motores
    WHERE nombre = 'EMRAX 228 - Adaptado'
);

SET @mhev = (
    SELECT id_motor FROM motores
    WHERE nombre = 'EMRAX 188 - Adaptado'
);


-- Motor de combustion interna

INSERT INTO motores_ice (
    id_motor, tipo, cilindrada_cm3,
    numero_cilindros, relacion_compresion,
    eficiencia_termica
)
VALUES
(@mice, 'ICE', 599, 4, 12.5, 0.30);


-- Motores electricos

INSERT INTO motores_ev (
    id_motor, tipo,
    voltaje_nominal_v, corriente_max_a,
    eficiencia_motor, eficiencia_inversor,
    potencia_regenerativa_max_kw
)
VALUES
(@mev,  'EV', 400, 250, 0.94, 0.97, 35),
(@mhev, 'EV', 144, 230, 0.92, 0.96, 15);


-- Asignacion de motores

INSERT INTO configuracion_motores (
    id_configuracion, id_motor, tipo, relacion_fija
)
VALUES
(@cice, @mice, 'ICE', NULL),
(@cev,  @mev,  'EV', 4.20),
(@chev, @mice, 'ICE', NULL),
(@chev, @mhev, 'EV', 5.00);


-- Curvas de torque

INSERT INTO curvas_motor (
    id_motor, rpm, torque_nm
)
VALUES

-- Yamaha R6 adaptado

(@mice, 1500,  30),
(@mice, 2000,  33),
(@mice, 3000,  38),
(@mice, 4000,  41),
(@mice, 5000,  45),
(@mice, 6000,  49),
(@mice, 7000,  54),
(@mice, 8000,  57),
(@mice, 9000,  60),
(@mice, 10000, 59),
(@mice, 10500, 58),
(@mice, 11000, 56),
(@mice, 11500, 51),
(@mice, 12000, 45),

-- EMRAX 228 adaptado

(@mev, 0,     180),
(@mev, 1000,  180),
(@mev, 2000,  180),
(@mev, 3000,  180),
(@mev, 4000,  180),
(@mev, 4500,  165),
(@mev, 5000,  150),
(@mev, 6000,  125),
(@mev, 7000,  105),
(@mev, 8000,  90),
(@mev, 9000,  75),
(@mev, 10000, 60),

-- EMRAX 188 adaptado

(@mhev, 0,     65),
(@mhev, 1000,  65),
(@mhev, 2000,  65),
(@mhev, 3000,  65),
(@mhev, 3500,  65),
(@mhev, 4000,  59),
(@mhev, 5000,  47),
(@mhev, 6000,  39),
(@mhev, 7000,  33),
(@mhev, 8000,  29),
(@mhev, 9000,  26),
(@mhev, 10000, 23);


-- Transmisiones

INSERT INTO transmisiones (
    id_configuracion, relacion_final,
    eficiencia_mecanica, rpm_cambio, tiempo_cambio_s
)
VALUES
(@cice, 4.50, 0.92, 11500, 0.15),
(@cev,  1.00, 0.96, 0,     0),
(@chev, 4.30, 0.93, 11500, 0.15);

SET @tice = (
    SELECT id_transmision FROM transmisiones
    WHERE id_configuracion = @cice
);

SET @tev = (
    SELECT id_transmision FROM transmisiones
    WHERE id_configuracion = @cev
);

SET @thev = (
    SELECT id_transmision FROM transmisiones
    WHERE id_configuracion = @chev
);


-- Relaciones de marcha

INSERT INTO marchas (
    id_transmision, numero_marcha, relacion
)
VALUES
(@tice, 1, 2.85),
(@tice, 2, 2.10),
(@tice, 3, 1.65),
(@tice, 4, 1.38),
(@tice, 5, 1.19),
(@tice, 6, 1.05),

(@tev, 1, 1.00),

(@thev, 1, 2.85),
(@thev, 2, 2.10),
(@thev, 3, 1.65),
(@thev, 4, 1.38),
(@thev, 5, 1.19),
(@thev, 6, 1.05);


-- Baterias

INSERT INTO baterias (
    id_configuracion, masa_kg,
    voltaje_nominal_v, capacidad_ah,
    resistencia_interna_ohm,
    corriente_descarga_max_a,
    corriente_carga_max_a,
    soc_inicial, soc_minimo, soc_maximo
)
VALUES
(@cev, 65, 400, 18, 0.08,
 250, 100, 0.95, 0.15, 0.98),

(@chev, 25, 144, 15, 0.04,
 230, 120, 0.95, 0.20, 0.98);


-- Combustibles

INSERT INTO combustibles (
    nombre, densidad_kg_l, pci_mj_kg, referencia
)
VALUES
(
    'Gasolina 98 RON',
    0.745,
    43.0,
    'Propiedades nominales asumidas para simulacion'
);

SET @gasolina = (
    SELECT id_combustible FROM combustibles
    WHERE nombre = 'Gasolina 98 RON'
);


-- Depositos de combustible

INSERT INTO depositos (
    id_configuracion, id_combustible,
    capacidad_l, masa_combustible_inicial_kg
)
VALUES
(@cice, @gasolina, 8, 5),
(@chev, @gasolina, 6, 4);


-- Gestion energetica hibrida

INSERT INTO estrategias_hibridas (
    id_configuracion, modo,
    fraccion_torque_electrico,
    soc_minimo_asistencia,
    regeneracion_activa
)
VALUES
(@chev, 'EQUILIBRADO', 0.30, 0.25, TRUE);


-- Pruebas dinamicas

INSERT INTO pruebas (
    nombre, tipo, distancia_m,
    radio_curvatura_m, velocidad_inicial_m_s
)
VALUES
('Acceleration 75m', 'ACELERACION', 75, NULL, 0),
('Skidpad', 'SKIDPAD', NULL, 9.125, 0),
('Braking 100-0', 'FRENADO', NULL, NULL, 100.0 / 3.6);


-- Condiciones de prueba

INSERT INTO condiciones_prueba (
    nombre, temperatura_ambiente_c,
    densidad_aire_kg_m3, pendiente_rad,
    viento_frontal_m_s, factor_adherencia
)
VALUES
('Condiciones de referencia', 25, 1.184, 0, 0, 1.00),
('Baja adherencia',            25, 1.184, 0, 0, 0.65),
('Viento frontal',             25, 1.184, 0, 5, 1.00),
('Pendiente ascendente',       25, 1.184, 0.05, 0, 1.00),
('Temperatura elevada',        35, 1.145, 0, 0, 1.00),
('Temperatura reducida',       15, 1.225, 0, 0, 1.00);


-- Consulta general de los monoplazas

SELECT
    m.nombre AS monoplaza,
    m.tipo AS propulsion,
    c.masa_vehiculo_kg,
    c.masa_piloto_kg,

    c.masa_vehiculo_kg + c.masa_piloto_kg
        AS masa_total_kg,

    SUM(mt.potencia_max_kw)
        AS potencia_instalada_kw,

    ROUND(
        SUM(mt.potencia_max_kw) * 1000 /
        (c.masa_vehiculo_kg + c.masa_piloto_kg),
        2
    ) AS potencia_masa_w_kg

FROM monoplazas m

INNER JOIN configuraciones c
    ON m.id_monoplaza = c.id_monoplaza

INNER JOIN configuracion_motores cm
    ON c.id_configuracion = cm.id_configuracion

INNER JOIN motores mt
    ON cm.id_motor = mt.id_motor

GROUP BY
    m.id_monoplaza,
    m.nombre,
    m.tipo,
    c.id_configuracion,
    c.masa_vehiculo_kg,
    c.masa_piloto_kg

ORDER BY potencia_masa_w_kg DESC;


-- Curvas de potencia

SELECT
    m.nombre AS motor,
    m.tipo,
    c.rpm,
    c.torque_nm,
    ROUND(
        c.torque_nm * c.rpm * 2 * PI() / 60000,
        2
    ) AS potencia_kw

FROM curvas_motor c

INNER JOIN motores m
    ON c.id_motor = m.id_motor

ORDER BY m.id_motor, c.rpm;


-- Capacidad energetica de las baterias

SELECT
    m.nombre AS monoplaza,
    b.voltaje_nominal_v,
    b.capacidad_ah,

    ROUND(
        b.voltaje_nominal_v * b.capacidad_ah / 1000,
        2
    ) AS capacidad_nominal_kwh,

    ROUND(
        b.voltaje_nominal_v * b.capacidad_ah *
        (b.soc_inicial - b.soc_minimo) / 1000,
        2
    ) AS energia_disponible_kwh

FROM baterias b

INNER JOIN configuraciones c
    ON b.id_configuracion = c.id_configuracion

INNER JOIN monoplazas m
    ON c.id_monoplaza = m.id_monoplaza;


-- Verificacion de registros

SELECT 'monoplazas' AS tabla, COUNT(*) AS registros
FROM monoplazas
UNION ALL
SELECT 'configuraciones', COUNT(*) FROM configuraciones
UNION ALL
SELECT 'aerodinamica', COUNT(*) FROM aerodinamica
UNION ALL
SELECT 'neumaticos', COUNT(*) FROM neumaticos
UNION ALL
SELECT 'frenos', COUNT(*) FROM frenos
UNION ALL
SELECT 'motores', COUNT(*) FROM motores
UNION ALL
SELECT 'motores_ice', COUNT(*) FROM motores_ice
UNION ALL
SELECT 'motores_ev', COUNT(*) FROM motores_ev
UNION ALL
SELECT 'curvas_motor', COUNT(*) FROM curvas_motor
UNION ALL
SELECT 'configuracion_motores', COUNT(*) FROM configuracion_motores
UNION ALL
SELECT 'transmisiones', COUNT(*) FROM transmisiones
UNION ALL
SELECT 'marchas', COUNT(*) FROM marchas
UNION ALL
SELECT 'baterias', COUNT(*) FROM baterias
UNION ALL
SELECT 'combustibles', COUNT(*) FROM combustibles
UNION ALL
SELECT 'depositos', COUNT(*) FROM depositos
UNION ALL
SELECT 'estrategias_hibridas', COUNT(*) FROM estrategias_hibridas
UNION ALL
SELECT 'pruebas', COUNT(*) FROM pruebas
UNION ALL
SELECT 'condiciones_prueba', COUNT(*) FROM condiciones_prueba
UNION ALL
SELECT 'simulaciones', COUNT(*) FROM simulaciones
UNION ALL
SELECT 'telemetria', COUNT(*) FROM telemetria	
UNION ALL
SELECT 'resultados', COUNT(*) FROM resultados;


-- Confirmacion de la transaccion

COMMIT;