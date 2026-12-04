-- Migración manual para una instalación existente. Ejecutar una sola vez.
USE fsae_db;
ALTER TABLE simulaciones
    ADD COLUMN entradas JSON NULL,
    ADD COLUMN contexto CHAR(64) CHARACTER SET ascii NULL,
    ADD COLUMN variante VARCHAR(60) NULL,
    ADD INDEX idx_simulacion_comparacion (id_prueba, id_condicion, contexto, variante);
