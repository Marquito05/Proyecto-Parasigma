#!/usr/bin/env bash
# =============================================================================================
#  Pruebas automáticas de la Parte 1 del Buscador SistOpe (Entrega 4, problema 1)
#
#  Uso, desde la raíz del proyecto (la carpeta que tiene el Makefile y el .env):
#      bash pruebas/probar_parte1.sh
#  La prueba del menú inicia sesión con Mesmer / 21032190 (perfil ADMIN). Para usar otro usuario:
#      USUARIO=otro CLAVE=su_clave bash pruebas/probar_parte1.sh
#
#  Las pruebas corren en una carpeta temporal con una copia del .env: tu .env, tus datos y tu log
#  de consultas NO se modifican. Sirven también cuando las Partes 2 y 3 ya estén listas.
# =============================================================================================

USUARIO=${USUARIO:-Mesmer}
CLAVE=${CLAVE:-21032190}
RAIZ=$(pwd)
DIR_PRUEBAS=$(cd "$(dirname "$0")" && pwd)

aprobadas=0; fallidas=0; omitidas=0
ok()      { printf '  [OK]       %s\n' "$1"; aprobadas=$((aprobadas + 1)); }
falla()   { printf '  [FALLA]    %s\n' "$1"; [ -n "${2:-}" ] && printf '             %s\n' "$2"; fallidas=$((fallidas + 1)); }
omitida() { printf '  [OMITIDA]  %s\n' "$1"; [ -n "${2:-}" ] && printf '             %s\n' "$2"; omitidas=$((omitidas + 1)); }
info()    { printf '             %s\n' "$1"; }

# ---------------------------------------------------------------------------------------------
# 0. Revisiones previas: carpeta, compilación y .env (se compila antes: el .env apunta a los programas de bin/)
# ---------------------------------------------------------------------------------------------
if [ ! -f Makefile ] || [ ! -d programs/buscador ] || [ ! -f .env ]; then
    echo "ERROR! Ejecuta este script desde la raíz del proyecto (la carpeta con el Makefile, el .env y programs/buscador)."
    exit 1
fi

echo "=== Compilación ==="
echo "  Compilando con make (la primera vez puede tardar un poco)..."
if make > /tmp/make_$$.txt 2>&1; then
    echo "  [OK]       make terminó sin errores"
else
    tail -n 15 /tmp/make_$$.txt
    rm -f /tmp/make_$$.txt
    echo "ERROR! La compilación falló (arriba está el final de la salida de make)."
    # La causa más común es una carpeta incompleta o un .env con problemas: la revisión lo explica
    [ -f "$DIR_PRUEBAS/verificar_env.sh" ] && echo && bash "$DIR_PRUEBAS/verificar_env.sh"
    exit 1
fi
rm -f /tmp/make_$$.txt

echo
echo "=== Revisión del .env ==="
if [ -f "$DIR_PRUEBAS/verificar_env.sh" ]; then
    if ! bash "$DIR_PRUEBAS/verificar_env.sh" > /tmp/verificar_env_$$.txt 2>&1; then
        cat /tmp/verificar_env_$$.txt
        rm -f /tmp/verificar_env_$$.txt
        echo
        echo "Corrige primero lo que se indica arriba y vuelve a ejecutar las pruebas."
        exit 1
    fi
    rm -f /tmp/verificar_env_$$.txt
    echo "  [OK]       El .env está bien (detalle: bash pruebas/verificar_env.sh)"
else
    echo "  (no se encontró verificar_env.sh junto a este script: se omite la revisión del .env)"
fi

if ! command -v python3 > /dev/null; then
    echo "AVISO: no está python3; se omiten las revisiones del JSON y del log."
fi

# ---------------------------------------------------------------------------------------------
# Carpeta temporal: los programas y los datos son los del proyecto (enlaces), el .env es una copia.
# Así se pueden probar errores de configuración sin tocar tu .env.
# ---------------------------------------------------------------------------------------------
TMP=$(mktemp -d)
trap 'exec 3>&- 2>/dev/null; rm -rf "$TMP"' EXIT
ln -s "$RAIZ/bin" "$TMP/bin"
ln -s "$RAIZ/data" "$TMP/data"
[ -d "$RAIZ/python" ] && ln -s "$RAIZ/python" "$TMP/python"
cp "$RAIZ/.env" "$TMP/.env.base"
sed -i '/^PATH_LOG_BUSCADOR=/d; /^PATH_GRAFICOS_BUSCADOR=/d' "$TMP/.env.base"
printf '\nPATH_LOG_BUSCADOR=log_prueba.jsonl\nPATH_GRAFICOS_BUSCADOR=graficos_prueba\n' >> "$TMP/.env.base"
cd "$TMP" || exit 1

# env_prueba [NOMBRE=valor ...] [-NOMBRE ...]: deja el .env de prueba con esos cambios
env_prueba() {
    cp .env.base .env
    local cambio
    for cambio in "$@"; do
        if [[ "$cambio" == -* ]]; then
            sed -i "/^${cambio#-}=/d" .env
        else
            sed -i "/^${cambio%%=*}=/d" .env
            printf '\n%s\n' "$cambio" >> .env
        fi
    done
}

# El proceso con ese PID ya no existe
termino() { ! kill -0 "$1" 2> /dev/null; }

# Ejecuta el menú con la opción 9 y vuelve a salir (sirve para las validaciones del punto 1.2)
menu_opcion_9() {
    printf '9\n\n0\n' | timeout 20 ./bin/main -u "$USUARIO" -p "$CLAVE" -f data/1984.txt > menu.txt 2>&1
}

echo
echo "=== Pruebas de la Parte 1 ==="

# ---------------------------------------------------------------------------------------------
# 1. El MOTOR responde solo (sin la CACHE ni el BUSCADOR)
# ---------------------------------------------------------------------------------------------
env_prueba
printf '{"query":"anillo rojo"}\n' | timeout 10 ./bin/motor_busqueda > motor.txt 2> /dev/null
if command -v python3 > /dev/null; then
    if detalle=$(python3 - motor.txt <<'EOF' 2>&1
import json, sys
lineas = [l for l in open(sys.argv[1], encoding="utf-8") if l.strip()]
assert len(lineas) == 2, f"se esperaban 2 líneas (LISTO y respuesta) y llegaron {len(lineas)}"
listo, resp = json.loads(lineas[0]), json.loads(lineas[1])
assert listo.get("estado") == "LISTO", "la primera línea no es el aviso LISTO"
assert resp.get("query") == "anillo rojo" and "respuesta" in resp, "la respuesta no trae query o respuesta"
EOF
    ); then ok "1. El MOTOR responde solo: aviso LISTO y una respuesta JSON por consulta"
    else falla "1. El MOTOR responde solo" "$detalle"; fi
else
    omitida "1. El MOTOR responde solo" "falta python3"
fi

# ---------------------------------------------------------------------------------------------
# 2. La CACHE responde sola (ella misma crea al MOTOR)
# ---------------------------------------------------------------------------------------------
printf '{"query":"anillo rojo"}\n' | timeout 10 ./bin/cache > cache.txt 2> /dev/null
if command -v python3 > /dev/null; then
    if detalle=$(python3 - cache.txt <<'EOF' 2>&1
import json, sys
lineas = [l for l in open(sys.argv[1], encoding="utf-8") if l.strip()]
assert len(lineas) == 2, f"se esperaban 2 líneas (LISTO y respuesta) y llegaron {len(lineas)}"
listo, resp = json.loads(lineas[0]), json.loads(lineas[1])
assert listo.get("estado") == "LISTO" and "pid_motor" in listo, "la primera línea no es el aviso LISTO con pid_motor"
assert resp.get("query") == "anillo rojo", "la respuesta no trae la query"
assert resp.get("origen_respuesta") in ("CACHE", "MOTOR_BUSQUEDA"), f"origen_respuesta inválido: {resp.get('origen_respuesta')}"
EOF
    ); then ok "2. La CACHE responde sola y crea al MOTOR"
    else falla "2. La CACHE responde sola" "$detalle"; fi
else
    omitida "2. La CACHE responde sola" "falta python3"
fi

# ---------------------------------------------------------------------------------------------
# 3. BUSCADOR completo: consultas, JSON, normalización, log y cierre
# ---------------------------------------------------------------------------------------------
env_prueba
printf 'anillo rojo\nAnillo, ROJO!\nxyz123\n!!!\nsalir\n' | timeout 20 ./bin/buscador > buscador.txt 2>&1
codigo=$?
pid_bus=$(grep -oE '^PID: [0-9]+' buscador.txt | grep -oE '[0-9]+')
pid_cache=$(grep -oE 'CACHE \(PID [0-9]+\) ->' buscador.txt | grep -oE '[0-9]+')
pid_motor=$(grep -oE 'MOTOR DE BÚSQUEDA \(PID [0-9]+\)' buscador.txt | grep -oE '[0-9]+')
sleep 0.3
problemas=""
[ $codigo -eq 0 ] || problemas+="terminó con código $codigo; "
[ -n "$pid_bus" ] || problemas+="no muestra 'PID: ...'; "
[ -n "$pid_cache" ] && [ -n "$pid_motor" ] || problemas+="no muestra los PID de la CACHE y el MOTOR; "
[ "$(grep -c '"tiempo_total_ms"' buscador.txt)" -eq 3 ] || problemas+="no mostró 3 respuestas JSON; "
grep -q 'no tiene palabras válidas' buscador.txt || problemas+="no rechazó la consulta '!!!'; "
grep -qE 'CACHE \(PID [0-9]+\) terminó con código 0' buscador.txt || problemas+="la CACHE no terminó con código 0; "
[ -n "$pid_cache" ] && ! termino "$pid_cache" && problemas+="la CACHE sigue corriendo; "
[ -n "$pid_motor" ] && ! termino "$pid_motor" && problemas+="el MOTOR sigue corriendo; "
if [ -z "$problemas" ]; then ok "3. BUSCADOR: PID, 3 respuestas JSON, consulta vacía rechazada y cierre de los 3 procesos"
else falla "3. BUSCADOR completo" "$problemas(salida en $TMP/buscador.txt)"; fi

if command -v python3 > /dev/null && [ -n "$pid_bus" ]; then
    if detalle=$(python3 - log_prueba.jsonl "$pid_bus" <<'EOF' 2>&1
import json, sys
regs = [json.loads(l) for l in open(sys.argv[1], encoding="utf-8") if l.strip()]
campos = {"fecha_hora", "pid", "query", "origen_respuesta", "tiempo_cache_ms", "tiempo_motor_ms", "tiempo_total_ms", "cantidad_resultados"}
assert len(regs) == 3, f"se esperaban 3 registros y hay {len(regs)}"
for r in regs:
    assert set(r) == campos, f"campos distintos a los esperados: {sorted(r)}"
    assert r["pid"] == int(sys.argv[2]), "el PID del log no es el del BUSCADOR"
    assert r["origen_respuesta"] in ("CACHE", "MOTOR_BUSQUEDA"), f"origen_respuesta inválido: {r['origen_respuesta']}"
    assert r["tiempo_total_ms"] >= r["tiempo_cache_ms"] + r["tiempo_motor_ms"], \
        "tiempo_total_ms es menor que caché + motor (¿la CACHE cuenta la espera del motor en tiempo_cache_ms?)"
consultas = [r["query"] for r in regs]
assert consultas == ["anillo rojo", "anillo rojo", "xyz123"], f"consultas registradas: {consultas}"
print(regs[1]["origen_respuesta"])
EOF
    ); then
        ok "4. Log JSONL: 3 registros válidos, con todos los campos y 'Anillo, ROJO!' normalizada a 'anillo rojo'"
        if [ "$detalle" = "CACHE" ]; then info "La consulta repetida salió de la CACHE: la caché de la Parte 2 está funcionando."
        else info "La consulta repetida salió del MOTOR (normal mientras la caché sea la versión provisoria)."; fi
    else falla "4. Log JSONL" "$detalle"; fi
else
    omitida "4. Log JSONL" "falta python3 o el PID del BUSCADOR"
fi

# ---------------------------------------------------------------------------------------------
# 5. Ctrl+C: se simula enviando SIGINT al BUSCADOR mientras espera una consulta
# ---------------------------------------------------------------------------------------------
env_prueba
mkfifo entrada
(exec ./bin/buscador < entrada > ctrlc.txt 2>&1) &
pid_bus=$!
exec 3> entrada
for _ in $(seq 50); do grep -q 'Ingrese consulta' ctrlc.txt 2> /dev/null && break; sleep 0.1; done
printf 'anillo rojo\n' >&3
for _ in $(seq 50); do grep -q 'Ingrese nueva consulta' ctrlc.txt 2> /dev/null && break; sleep 0.1; done
pid_cache=$(grep -oE 'CACHE \(PID [0-9]+\) ->' ctrlc.txt | grep -oE '[0-9]+')
pid_motor=$(grep -oE 'MOTOR DE BÚSQUEDA \(PID [0-9]+\)' ctrlc.txt | grep -oE '[0-9]+')
kill -INT "$pid_bus" 2> /dev/null
wait "$pid_bus"
codigo=$?
exec 3>&-
sleep 0.3
problemas=""
[ $codigo -eq 0 ] || problemas+="terminó con código $codigo; "
grep -q 'Finalizando el buscador' ctrlc.txt || problemas+="no mostró 'Finalizando el buscador'; "
grep -qE 'CACHE \(PID [0-9]+\) terminó con código 0' ctrlc.txt || problemas+="la CACHE no terminó con código 0; "
[ -n "$pid_cache" ] && ! termino "$pid_cache" && problemas+="la CACHE sigue corriendo; "
[ -n "$pid_motor" ] && ! termino "$pid_motor" && problemas+="el MOTOR sigue corriendo; "
if [ -z "$problemas" ]; then ok "5. Ctrl+C (SIGINT): el BUSCADOR termina en orden y no quedan procesos"
else falla "5. Ctrl+C" "$problemas(salida en $TMP/ctrlc.txt)"; fi

# ---------------------------------------------------------------------------------------------
# 6 a 8. Errores de configuración del BUSCADOR: debe avisar y terminar con código 1
# ---------------------------------------------------------------------------------------------
probar_error() { # probar_error DESCRIPCION TEXTO_ESPERADO CAMBIOS_DEL_ENV...
    local descripcion=$1 esperado=$2
    shift 2
    env_prueba "$@"
    printf 'anillo\nsalir\n' | timeout 20 ./bin/buscador > error.txt 2>&1
    local codigo=$?
    if [ $codigo -eq 1 ] && grep -q "$esperado" error.txt; then ok "$descripcion"
    else falla "$descripcion" "código $codigo; se esperaba el mensaje: $esperado"; fi
}
probar_error "6. Falta PATH_CACHE en el .env: lo avisa" "Falta la variable PATH_CACHE" -PATH_CACHE
probar_error "7. PATH_CACHE apunta a un programa que no existe: lo avisa" "No se encontró el programa CACHE" PATH_CACHE=./bin/no_existe
probar_error "8. La carpeta del log no existe: lo avisa" "No existe la carpeta" PATH_LOG_BUSCADOR=no_existe/log.jsonl

# ---------------------------------------------------------------------------------------------
# 9 a 12. Menú, punto 1.2: el índice y el mapa se validan ANTES de ejecutar el buscador
# ---------------------------------------------------------------------------------------------
env_prueba
printf '0\n' | timeout 20 ./bin/main -u "$USUARIO" -p "$CLAVE" -f data/1984.txt > menu.txt 2>&1
if ! grep -q 'MENU PRINCIPAL' menu.txt; then
    omitida "9 a 12. Validaciones del menú (punto 1.2)" "no se pudo iniciar sesión con $USUARIO; usa USUARIO=... CLAVE=... (perfil ADMIN)"
else
    : > vacio.idx
    probar_menu() { # probar_menu DESCRIPCION TEXTO_ESPERADO CAMBIOS_DEL_ENV...
        local descripcion=$1 esperado=$2
        shift 2
        env_prueba "$@"
        menu_opcion_9
        if grep -q "$esperado" menu.txt && ! grep -q 'Ejecutando: exec' menu.txt; then ok "$descripcion"
        else falla "$descripcion" "se esperaba el mensaje '$esperado' y que el buscador no se ejecutara"; fi
    }
    probar_menu "9. Índice inexistente: error antes de ejecutar" "No existe el índice invertido" INDICE_FILE=no_existe.idx
    probar_menu "10. Índice vacío: error antes de ejecutar" "está vacío" INDICE_FILE=vacio.idx
    probar_menu "11. Índice con otro formato: error antes de ejecutar" "no tiene el formato" INDICE_FILE=data/mapa_libros.txt
    probar_menu "12. Mapa de libros inexistente: error antes de ejecutar" "No existe el mapa de libros" MAPA_LIBROS_FILE=no_existe.txt
fi

# ---------------------------------------------------------------------------------------------
echo
echo "Resultado: $aprobadas aprobadas, $fallidas fallidas, $omitidas omitidas."
cd "$RAIZ" || true
if [ $fallidas -gt 0 ]; then
    trap - EXIT
    echo "Los archivos de las pruebas quedaron en $TMP para revisarlos."
    exit 1
fi
exit 0
