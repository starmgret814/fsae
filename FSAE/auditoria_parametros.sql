-- Auditoría de solo lectura para los parámetros conceptuales existentes.
USE fsae_db;
SELECT m.nombre, m.potencia_max_kw AS potencia_declarada_kw,
       ROUND(MAX(cv.rpm * cv.torque_nm * 2 * PI() / 60000), 3) AS pico_en_nodos_kw,
       MIN(cv.rpm) AS inicio_curva_rpm, MAX(cv.rpm) AS fin_curva_rpm,
       m.rpm_min, m.rpm_max
FROM motores m JOIN curvas_motor cv USING (id_motor)
GROUP BY m.id_motor;

SELECT c.id_configuracion, b.voltaje_nominal_v, e.voltaje_nominal_v AS voltaje_motor_v,
       LEAST(b.corriente_descarga_max_a, e.corriente_max_a,
           IF(b.resistencia_interna_ohm > 0, b.voltaje_nominal_v / (2 * b.resistencia_interna_ohm), b.corriente_descarga_max_a)) AS limite_a,
       ROUND(b.voltaje_nominal_v * b.capacidad_ah / 1000, 3) AS capacidad_kwh,
       ROUND(b.voltaje_nominal_v * b.capacidad_ah * (b.soc_inicial - b.soc_minimo) / 1000, 3) AS margen_bateria_kwh,
       ROUND(b.voltaje_nominal_v * b.capacidad_ah *
           GREATEST(0, b.soc_inicial - GREATEST(b.soc_minimo, COALESCE(h.soc_minimo_asistencia,b.soc_minimo))) / 1000, 3)
           AS margen_asistencia_kwh
FROM configuraciones c JOIN baterias b USING (id_configuracion)
JOIN configuracion_motores cm USING (id_configuracion)
JOIN motores_ev e ON e.id_motor = cm.id_motor
LEFT JOIN estrategias_hibridas h USING (id_configuracion)
WHERE cm.tipo = 'EV';

SELECT t.id_configuracion, ma.numero_marcha, t.relacion_final * ma.relacion AS reduccion_ice,
       cm.relacion_fija AS reduccion_ev
FROM transmisiones t JOIN marchas ma USING (id_transmision)
LEFT JOIN configuracion_motores cm ON cm.id_configuracion=t.id_configuracion AND cm.tipo='EV'
ORDER BY t.id_configuracion, ma.numero_marcha;
