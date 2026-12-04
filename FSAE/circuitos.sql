-- Ejecutar con una cuenta de migración después de trazabilidad.sql.
USE fsae_db;

ALTER TABLE pruebas MODIFY tipo ENUM('ACELERACION','FRENADO','SKIDPAD','CIRCUITO') NOT NULL;

INSERT INTO pruebas (nombre,tipo)
SELECT 'Vuelta de circuito','CIRCUITO'
WHERE NOT EXISTS (SELECT 1 FROM pruebas WHERE tipo='CIRCUITO');

CREATE TABLE IF NOT EXISTS circuitos (
    id_circuito INT AUTO_INCREMENT PRIMARY KEY,
    nombre VARCHAR(100) NOT NULL UNIQUE,
    origen ENUM('CONCEPTUAL','CSV') NOT NULL,
    longitud_m DOUBLE NOT NULL CHECK (longitud_m > 0)
);

CREATE TABLE IF NOT EXISTS sectores_circuito (
    id_circuito INT NOT NULL,
    sector INT NOT NULL,
    nombre VARCHAR(60) NOT NULL,
    inicio_m DOUBLE NOT NULL,
    fin_m DOUBLE NOT NULL,
    PRIMARY KEY (id_circuito,sector),
    FOREIGN KEY (id_circuito) REFERENCES circuitos(id_circuito),
    CHECK (sector > 0 AND inicio_m >= 0 AND fin_m > inicio_m)
);

CREATE TABLE IF NOT EXISTS puntos_circuito (
    id_circuito INT NOT NULL,
    punto INT NOT NULL,
    sector INT NOT NULL,
    x_m DOUBLE NOT NULL,
    y_m DOUBLE NOT NULL,
    elevacion_m DOUBLE NOT NULL,
    distancia_m DOUBLE NOT NULL,
    curvatura_inv_m DOUBLE NOT NULL,
    pendiente_rad DOUBLE NOT NULL,
    adherencia DOUBLE NOT NULL,
    PRIMARY KEY (id_circuito,punto),
    FOREIGN KEY (id_circuito,sector) REFERENCES sectores_circuito(id_circuito,sector),
    CHECK (punto >= 0 AND distancia_m >= 0 AND adherencia > 0)
);

CREATE TABLE IF NOT EXISTS vueltas_circuito (
    id_simulacion INT PRIMARY KEY,
    id_circuito INT NOT NULL,
    salida ENUM('LANZADA','REPOSO') NOT NULL,
    paso_m DOUBLE NOT NULL CHECK (paso_m > 0),
    FOREIGN KEY (id_circuito) REFERENCES circuitos(id_circuito),
    FOREIGN KEY (id_simulacion) REFERENCES simulaciones(id_simulacion),
    INDEX idx_vueltas_cohorte (id_circuito,salida,paso_m)
);

CREATE TABLE IF NOT EXISTS telemetria_circuito (
    id_simulacion INT NOT NULL,
    numero_muestra INT NOT NULL,
    sector INT NOT NULL,
    x_m DOUBLE NOT NULL,
    y_m DOUBLE NOT NULL,
    elevacion_m DOUBLE NOT NULL,
    curvatura_inv_m DOUBLE NOT NULL,
    acelerador DOUBLE NOT NULL,
    freno DOUBLE NOT NULL,
    energia_combustible_j DOUBLE NULL,
    PRIMARY KEY (id_simulacion,numero_muestra),
    FOREIGN KEY (id_simulacion) REFERENCES vueltas_circuito(id_simulacion),
    FOREIGN KEY (id_simulacion,numero_muestra) REFERENCES telemetria(id_simulacion,numero_muestra),
    CHECK (sector > 0 AND acelerador BETWEEN 0 AND 1 AND freno BETWEEN 0 AND 1)
);
