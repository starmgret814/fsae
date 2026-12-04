CREATE DATABASE IF NOT EXISTS fsae_db;
USE fsae_db;

-- Monoplazas y configuraciones

CREATE TABLE monoplazas (
    id_monoplaza INT AUTO_INCREMENT PRIMARY KEY,
    nombre VARCHAR(80) NOT NULL UNIQUE,
    tipo ENUM('ICE', 'EV', 'HEV') NOT NULL,
    temporada YEAR NOT NULL,
    descripcion VARCHAR(500),
    fecha_creacion TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE configuraciones (
    id_configuracion INT AUTO_INCREMENT PRIMARY KEY,
    id_monoplaza INT NOT NULL,
    nombre VARCHAR(80) NOT NULL,

    masa_vehiculo_kg DOUBLE NOT NULL,
    masa_piloto_kg DOUBLE NOT NULL,

    distancia_ejes_m DOUBLE NOT NULL,
    via_delantera_m DOUBLE NOT NULL,
    via_trasera_m DOUBLE NOT NULL,
    altura_cg_m DOUBLE NOT NULL,

    distribucion_delantera DOUBLE NOT NULL,
    traccion ENUM('FWD', 'RWD', 'AWD') NOT NULL,

    origen ENUM('REAL', 'ESTIMADO', 'HIPOTETICO') NOT NULL,
    referencia VARCHAR(500),
    fecha_creacion TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (id_monoplaza)
        REFERENCES monoplazas(id_monoplaza),

    UNIQUE (id_monoplaza, nombre),

    CHECK (masa_vehiculo_kg > 0),
    CHECK (masa_piloto_kg > 0),
    CHECK (distancia_ejes_m > 0),
    CHECK (via_delantera_m > 0),
    CHECK (via_trasera_m > 0),
    CHECK (altura_cg_m > 0),
    CHECK (distribucion_delantera BETWEEN 0 AND 1)
);

-- Dinámica vehicular

CREATE TABLE aerodinamica (
    id_configuracion INT PRIMARY KEY,

    area_frontal_m2 DOUBLE NOT NULL,
    coef_arrastre DOUBLE NOT NULL,
    coef_carga_aero DOUBLE NOT NULL,
    balance_delantero DOUBLE NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    CHECK (area_frontal_m2 > 0),
    CHECK (coef_arrastre >= 0),
    CHECK (coef_carga_aero >= 0),
    CHECK (balance_delantero BETWEEN 0 AND 1)
);

CREATE TABLE neumaticos (
    id_configuracion INT PRIMARY KEY,

    radio_efectivo_m DOUBLE NOT NULL,
    ancho_delantero_m DOUBLE NOT NULL,
    ancho_trasero_m DOUBLE NOT NULL,

    adherencia_longitudinal DOUBLE NOT NULL,
    adherencia_lateral DOUBLE NOT NULL,
    coef_rodadura DOUBLE NOT NULL,

    presion_delantera_kpa DOUBLE NOT NULL,
    presion_trasera_kpa DOUBLE NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    CHECK (radio_efectivo_m > 0),
    CHECK (ancho_delantero_m > 0),
    CHECK (ancho_trasero_m > 0),
    CHECK (adherencia_longitudinal > 0),
    CHECK (adherencia_lateral > 0),
    CHECK (coef_rodadura >= 0),
    CHECK (presion_delantera_kpa > 0),
    CHECK (presion_trasera_kpa > 0)
);

CREATE TABLE frenos (
    id_configuracion INT PRIMARY KEY,

    diametro_disco_delantero_m DOUBLE NOT NULL,
    diametro_disco_trasero_m DOUBLE NOT NULL,
    torque_max_total_nm DOUBLE NOT NULL,
    reparto_delantero DOUBLE NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    CHECK (diametro_disco_delantero_m > 0),
    CHECK (diametro_disco_trasero_m > 0),
    CHECK (torque_max_total_nm > 0),
    CHECK (reparto_delantero BETWEEN 0 AND 1)
);

-- Motores y curvas características

CREATE TABLE motores (
    id_motor INT AUTO_INCREMENT PRIMARY KEY,

    nombre VARCHAR(80) NOT NULL UNIQUE,
    tipo ENUM('ICE', 'EV') NOT NULL,

    masa_kg DOUBLE NOT NULL,
    potencia_max_kw DOUBLE NOT NULL,
    rpm_min DOUBLE NOT NULL,
    rpm_max DOUBLE NOT NULL,

    origen ENUM('REAL', 'ESTIMADO', 'HIPOTETICO') NOT NULL,
    referencia VARCHAR(500),

    UNIQUE (id_motor, tipo),

    CHECK (masa_kg > 0),
    CHECK (potencia_max_kw > 0),
    CHECK (rpm_min >= 0),
    CHECK (rpm_max > rpm_min)
);

CREATE TABLE motores_ice (
    id_motor INT PRIMARY KEY,
    tipo ENUM('ICE', 'EV') NOT NULL DEFAULT 'ICE',

    cilindrada_cm3 DOUBLE NOT NULL,
    numero_cilindros INT NOT NULL,
    relacion_compresion DOUBLE NOT NULL,
    eficiencia_termica DOUBLE NOT NULL,

    FOREIGN KEY (id_motor, tipo)
        REFERENCES motores(id_motor, tipo),

    CHECK (tipo = 'ICE'),
    CHECK (cilindrada_cm3 > 0),
    CHECK (numero_cilindros > 0),
    CHECK (relacion_compresion > 1),
    CHECK (eficiencia_termica > 0
           AND eficiencia_termica <= 1)
);

CREATE TABLE motores_ev (
    id_motor INT PRIMARY KEY,
    tipo ENUM('ICE', 'EV') NOT NULL DEFAULT 'EV',

    voltaje_nominal_v DOUBLE NOT NULL,
    corriente_max_a DOUBLE NOT NULL,

    eficiencia_motor DOUBLE NOT NULL,
    eficiencia_inversor DOUBLE NOT NULL,
    potencia_regenerativa_max_kw DOUBLE NOT NULL,

    FOREIGN KEY (id_motor, tipo)
        REFERENCES motores(id_motor, tipo),

    CHECK (tipo = 'EV'),
    CHECK (voltaje_nominal_v > 0),
    CHECK (corriente_max_a > 0),
    CHECK (eficiencia_motor > 0
           AND eficiencia_motor <= 1),
    CHECK (eficiencia_inversor > 0
           AND eficiencia_inversor <= 1),
    CHECK (potencia_regenerativa_max_kw >= 0)
);

CREATE TABLE curvas_motor (
    id_motor INT NOT NULL,
    rpm DOUBLE NOT NULL,
    torque_nm DOUBLE NOT NULL,

    PRIMARY KEY (id_motor, rpm),

    FOREIGN KEY (id_motor)
        REFERENCES motores(id_motor),

    CHECK (rpm >= 0),
    CHECK (torque_nm >= 0)
);

CREATE TABLE configuracion_motores (
    id_configuracion INT NOT NULL,
    id_motor INT NOT NULL,
    tipo ENUM('ICE', 'EV') NOT NULL,

    relacion_fija DOUBLE NULL,

    PRIMARY KEY (id_configuracion, tipo),

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    FOREIGN KEY (id_motor, tipo)
        REFERENCES motores(id_motor, tipo),

    CHECK (
        (tipo = 'ICE' AND relacion_fija IS NULL)
        OR
        (tipo = 'EV' AND relacion_fija IS NOT NULL
         AND relacion_fija > 0)
    )
);

-- Sistema de transmisión

CREATE TABLE transmisiones (
    id_transmision INT AUTO_INCREMENT PRIMARY KEY,
    id_configuracion INT NOT NULL UNIQUE,

    relacion_final DOUBLE NOT NULL,
    eficiencia_mecanica DOUBLE NOT NULL,
    rpm_cambio DOUBLE NOT NULL,
    tiempo_cambio_s DOUBLE NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    CHECK (relacion_final > 0),
    CHECK (eficiencia_mecanica > 0
           AND eficiencia_mecanica <= 1),
    CHECK (rpm_cambio >= 0),
    CHECK (tiempo_cambio_s >= 0)
);

CREATE TABLE marchas (
    id_transmision INT NOT NULL,
    numero_marcha INT NOT NULL,
    relacion DOUBLE NOT NULL,

    PRIMARY KEY (id_transmision, numero_marcha),

    FOREIGN KEY (id_transmision)
        REFERENCES transmisiones(id_transmision),

    CHECK (numero_marcha > 0),
    CHECK (relacion > 0)
);

-- Sistemas de almacenamiento y gestión energética

CREATE TABLE baterias (
    id_configuracion INT PRIMARY KEY,

    masa_kg DOUBLE NOT NULL,
    voltaje_nominal_v DOUBLE NOT NULL,
    capacidad_ah DOUBLE NOT NULL,
    resistencia_interna_ohm DOUBLE NOT NULL,

    corriente_descarga_max_a DOUBLE NOT NULL,
    corriente_carga_max_a DOUBLE NOT NULL,

    soc_inicial DOUBLE NOT NULL,
    soc_minimo DOUBLE NOT NULL,
    soc_maximo DOUBLE NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    CHECK (masa_kg > 0),
    CHECK (voltaje_nominal_v > 0),
    CHECK (capacidad_ah > 0),
    CHECK (resistencia_interna_ohm >= 0),
    CHECK (corriente_descarga_max_a > 0),
    CHECK (corriente_carga_max_a >= 0),

    CHECK (soc_minimo >= 0),
    CHECK (soc_maximo <= 1),
    CHECK (soc_maximo > soc_minimo),
    CHECK (soc_inicial BETWEEN soc_minimo AND soc_maximo)
);

CREATE TABLE combustibles (
    id_combustible INT AUTO_INCREMENT PRIMARY KEY,

    nombre VARCHAR(60) NOT NULL UNIQUE,
    densidad_kg_l DOUBLE NOT NULL,
    pci_mj_kg DOUBLE NOT NULL,
    referencia VARCHAR(500),

    CHECK (densidad_kg_l > 0),
    CHECK (pci_mj_kg > 0)
);

CREATE TABLE depositos (
    id_configuracion INT PRIMARY KEY,
    id_combustible INT NOT NULL,

    capacidad_l DOUBLE NOT NULL,
    masa_combustible_inicial_kg DOUBLE NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    FOREIGN KEY (id_combustible)
        REFERENCES combustibles(id_combustible),

    CHECK (capacidad_l > 0),
    CHECK (masa_combustible_inicial_kg >= 0)
);

CREATE TABLE estrategias_hibridas (
    id_configuracion INT PRIMARY KEY,

    modo ENUM(
        'RENDIMIENTO',
        'EQUILIBRADO',
        'AHORRO_ENERGETICO'
    ) NOT NULL,

    fraccion_torque_electrico DOUBLE NOT NULL,
    soc_minimo_asistencia DOUBLE NOT NULL,
    regeneracion_activa BOOLEAN NOT NULL,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    CHECK (fraccion_torque_electrico BETWEEN 0 AND 1),
    CHECK (soc_minimo_asistencia BETWEEN 0 AND 1)
);

-- Pruebas y simulaciones

CREATE TABLE pruebas (
    id_prueba INT AUTO_INCREMENT PRIMARY KEY,

    nombre VARCHAR(80) NOT NULL UNIQUE,
    tipo ENUM(
        'ACELERACION',
        'FRENADO',
        'SKIDPAD'
    ) NOT NULL,

    distancia_m DOUBLE,
    radio_curvatura_m DOUBLE,
    velocidad_inicial_m_s DOUBLE NOT NULL DEFAULT 0,

    CHECK (velocidad_inicial_m_s >= 0),

    CHECK (
        tipo <> 'ACELERACION'
        OR (distancia_m IS NOT NULL AND distancia_m > 0)
    ),

    CHECK (
        tipo <> 'SKIDPAD'
        OR (radio_curvatura_m IS NOT NULL
            AND radio_curvatura_m > 0)
    ),

    CHECK (
        tipo <> 'FRENADO'
        OR velocidad_inicial_m_s > 0
    )
);

CREATE TABLE condiciones_prueba (
    id_condicion INT AUTO_INCREMENT PRIMARY KEY,

    nombre VARCHAR(80) NOT NULL UNIQUE,

    temperatura_ambiente_c DOUBLE NOT NULL,
    densidad_aire_kg_m3 DOUBLE NOT NULL,

    pendiente_rad DOUBLE NOT NULL DEFAULT 0,
    viento_frontal_m_s DOUBLE NOT NULL DEFAULT 0,
    factor_adherencia DOUBLE NOT NULL DEFAULT 1,

    CHECK (temperatura_ambiente_c > -273.15),
    CHECK (densidad_aire_kg_m3 > 0),
    CHECK (factor_adherencia > 0)
);

CREATE TABLE simulaciones (
    id_simulacion INT AUTO_INCREMENT PRIMARY KEY,

    id_configuracion INT NOT NULL,
    id_prueba INT NOT NULL,
    id_condicion INT NOT NULL,

    paso_temporal_s DOUBLE NOT NULL,
    modelo_version VARCHAR(30) NOT NULL,

    estado ENUM(
        'PENDIENTE',
        'EN_PROCESO',
        'COMPLETADA',
        'ERROR'
    ) NOT NULL DEFAULT 'PENDIENTE',

    fecha TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (id_configuracion)
        REFERENCES configuraciones(id_configuracion),

    FOREIGN KEY (id_prueba)
        REFERENCES pruebas(id_prueba),

    FOREIGN KEY (id_condicion)
        REFERENCES condiciones_prueba(id_condicion),

    CHECK (paso_temporal_s > 0)
);

-- Telemetría y resultados

CREATE TABLE telemetria (
    id_simulacion INT NOT NULL,
    numero_muestra INT NOT NULL,

    tiempo_s DOUBLE NOT NULL,
    distancia_m DOUBLE NOT NULL,

    velocidad_m_s DOUBLE NOT NULL,
    aceleracion_x_m_s2 DOUBLE NOT NULL,
    aceleracion_y_m_s2 DOUBLE NOT NULL,

    rpm_ice DOUBLE,
    rpm_ev DOUBLE,
    marcha INT,

    torque_ice_nm DOUBLE,
    torque_ev_nm DOUBLE,

    potencia_ice_w DOUBLE,
    potencia_ev_w DOUBLE,

    fuerza_traccion_n DOUBLE NOT NULL,
    fuerza_arrastre_n DOUBLE NOT NULL,
    fuerza_rodadura_n DOUBLE NOT NULL,
    carga_aerodinamica_n DOUBLE NOT NULL,

    carga_delantera_n DOUBLE NOT NULL,
    carga_trasera_n DOUBLE NOT NULL,

    voltaje_terminal_v DOUBLE,
    corriente_a DOUBLE,
    soc DOUBLE,

    combustible_consumido_kg DOUBLE,
    energia_bateria_neta_j DOUBLE,

    PRIMARY KEY (id_simulacion, numero_muestra),

    INDEX idx_telemetria_tiempo (
        id_simulacion, tiempo_s
    ),

    FOREIGN KEY (id_simulacion)
        REFERENCES simulaciones(id_simulacion),

    CHECK (numero_muestra >= 0),
    CHECK (tiempo_s >= 0),
    CHECK (distancia_m >= 0),
    CHECK (velocidad_m_s >= 0),
    CHECK (soc BETWEEN 0 AND 1)
);

CREATE TABLE resultados (
    id_simulacion INT PRIMARY KEY,

    tiempo_total_s DOUBLE NOT NULL,
    distancia_total_m DOUBLE NOT NULL,

    velocidad_final_m_s DOUBLE NOT NULL,
    velocidad_maxima_m_s DOUBLE NOT NULL,

    aceleracion_long_max_m_s2 DOUBLE NOT NULL,
    aceleracion_lat_max_m_s2 DOUBLE NOT NULL,

    potencia_maxima_w DOUBLE NOT NULL,

    combustible_consumido_kg DOUBLE,
    energia_combustible_j DOUBLE,
    energia_bateria_neta_j DOUBLE,

    FOREIGN KEY (id_simulacion)
        REFERENCES simulaciones(id_simulacion),

    CHECK (tiempo_total_s >= 0),
    CHECK (distancia_total_m >= 0),
    CHECK (velocidad_final_m_s >= 0),
    CHECK (velocidad_maxima_m_s >= 0),
    CHECK (potencia_maxima_w >= 0)
);

-- CAntidad de tablas

SHOW TABLES;

SELECT COUNT(*) AS total_tablas
FROM information_schema.tables
WHERE table_schema = 'fsae_db'
AND table_type = 'BASE TABLE';