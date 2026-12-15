#!/usr/bin/env bash
# =============================================================================================
#  Revisa el archivo .env del proyecto y muestra cómo arreglar cada problema que encuentra.
#
#  Uso, desde la raíz del proyecto (la carpeta que tiene el Makefile y el .env):
#      bash pruebas/verificar_env.sh
#
#  No modifica nada: solo revisa y muestra los comandos para corregir.
#  Revisa el .env igual que lo lee el sistema (leerVariableEnv en src/env_config.cpp):
#    - el archivo .env se busca en la carpeta desde donde se ejecuta el programa;
#    - cada línea es NOMBRE=valor, sin espacios ni comillas;
#    - si una variable aparece dos veces, se usa SOLO la primera;
#    - las variables exportadas en la terminal (export) NO se usan.
# =============================================================================================

errores=0
avisos=0
ok()      { printf '  [OK]     %s\n' "$1"; }
error()   { printf '  [ERROR]  %s\n' "$1"; errores=$((errores + 1)); }
aviso()   { printf '  [AVISO]  %s\n' "$1"; avisos=$((avisos + 1)); }
arreglo() { printf '           Cómo arreglarlo: %s\n' "$1"; }

echo "Revisión del .env en: $(pwd)"
echo

# ----------------------------------------------------------------------------------------------
echo "1. Ubicación del archivo"
# ----------------------------------------------------------------------------------------------
if [ ! -f Makefile ] || [ ! -d programs ]; then
    error "Esta carpeta no es la raíz del proyecto (no tiene Makefile ni programs/)."
    arreglo "entra a la carpeta del proyecto (cd .../proyecto-parasigma) y ejecuta de nuevo."
    exit 1
fi
# El proyecto debe estar completo: los archivos de las entregas anteriores y todos los rules.mk que
# incluye el Makefile. Si faltan, lo más probable es que se haya descomprimido el zip de la Parte 1
# (que trae solo los archivos nuevos o modificados) en una carpeta vacía.
faltan=()
for archivo in src/main.cpp src/env_config.cpp src/utils.cpp $(grep -oE '^include[[:space:]]+[^[:space:]]+' Makefile | awk '{print $2}'); do
    [ -e "$archivo" ] || faltan+=("$archivo")
done
if [ ${#faltan[@]} -gt 0 ]; then
    error "Esta carpeta no tiene el proyecto completo: faltan ${#faltan[@]} archivos del repositorio (por ejemplo ${faltan[0]})."
    printf '           Pasa si se descomprime el zip de la Parte 1 en una carpeta vacía: el zip solo trae los archivos nuevos o modificados.\n'
    arreglo "clona el repositorio y copia estos archivos encima del clon (o aplica el parche dentro del clon)."
    exit 1
fi

if [ ! -f .env ]; then
    error "No existe el archivo .env en esta carpeta."
    arreglo "git checkout -- .env    (lo recupera desde el repositorio)"
    exit 1
fi
if [ ! -r .env ]; then
    error "No se puede leer el .env (permisos)."
    arreglo "chmod u+r .env"
    exit 1
fi
ok "El .env existe y se está ejecutando desde la raíz del proyecto."
echo

# ----------------------------------------------------------------------------------------------
echo "2. Formato del archivo"
# ----------------------------------------------------------------------------------------------
formato_ok=1

if [ "$(head -c 3 .env | od -An -tx1 | tr -d ' \n')" = "efbbbf" ]; then
    error "El .env empieza con una marca BOM invisible: la primera variable no se reconoce."
    arreglo "sed -i '1s/^\xEF\xBB\xBF//' .env"
    formato_ok=0
fi

if grep -q $'\r' .env; then
    aviso "El .env tiene finales de línea de Windows (\\r). El sistema los tolera, pero otros programas no."
    arreglo "sed -i 's/\r\$//' .env"
fi

if grep -qE '^(<<<<<<<|=======|>>>>>>>)' .env; then
    error "El .env tiene marcas de un conflicto de git sin resolver (líneas $(grep -nE '^(<<<<<<<|=======|>>>>>>>)' .env | cut -d: -f1 | paste -sd' ' -))."
    arreglo "abre el .env (nano .env), deja una sola versión de cada variable y borra las líneas <<<<<<<, ======= y >>>>>>>."
    formato_ok=0
fi

hay_export=0; hay_espacios=0; hay_comillas=0
n=0
while IFS= read -r linea || [ -n "$linea" ]; do
    n=$((n + 1))
    linea=${linea%$'\r'}
    [ -z "$linea" ] && continue
    case "$linea" in \#*|'<<<<<<<'*|'======='*|'>>>>>>>'*) continue ;; esac
    if [[ "$linea" != *=* ]]; then
        aviso "La línea $n no tiene '=' y se ignora: $linea"
        continue
    fi
    clave=${linea%%=*}
    valor=${linea#*=}
    if [[ "$clave" == export* ]]; then
        error "La línea $n empieza con 'export': $linea"
        hay_export=1
    elif [[ "$clave" =~ [[:space:]] || "$valor" =~ ^[[:space:]] || "$valor" =~ [[:space:]]$ ]]; then
        error "La línea $n tiene espacios de más (alrededor del '=' o al final): '$linea'"
        hay_espacios=1
    fi
    if [[ "$valor" == \"*\" || "$valor" == \'*\' ]]; then
        error "La línea $n tiene el valor entre comillas: $linea"
        hay_comillas=1
    fi
done < .env

[ $hay_export -eq 1 ] && arreglo "sed -i 's/^export //' .env" && formato_ok=0
[ $hay_espacios -eq 1 ] && arreglo "sed -i 's/^[[:space:]]*//; s/[[:space:]]*=[[:space:]]*/=/; s/[[:space:]]*\$//' .env" && formato_ok=0
[ $hay_comillas -eq 1 ] && arreglo "edita esas líneas y quita las comillas: NOMBRE=valor (nano .env)" && formato_ok=0

repetidas=$(sed 's/\r$//' .env | grep -vE '^(#|<<<<<<<|=======|>>>>>>>)' | grep '=' | cut -d= -f1 | sort | uniq -d)
if [ -n "$repetidas" ]; then
    while IFS= read -r nombre; do
        lineas=$(grep -n "^$nombre=" .env | cut -d: -f1 | paste -sd' ' -)
        error "La variable $nombre aparece varias veces (líneas $lineas). El sistema usa SOLO la primera."
    done <<< "$repetidas"
    arreglo "deja una sola línea por variable (nano .env)."
    formato_ok=0
fi

[ $formato_ok -eq 1 ] && ok "Formato correcto: una variable por línea, NOMBRE=valor."
echo

# ----------------------------------------------------------------------------------------------
echo "3. Variables y rutas"
# ----------------------------------------------------------------------------------------------
# Valor de una variable tal como lo lee el sistema: la primera línea "NOMBRE=..."
valor_de() {
    local linea
    while IFS= read -r linea || [ -n "$linea" ]; do
        linea=${linea%$'\r'}
        if [[ "$linea" == "$1="* ]]; then
            printf '%s' "${linea#*=}"
            return 0
        fi
    done < .env
    return 1
}

# revisar NOMBRE TIPO VALOR_SUGERIDO
revisar() {
    local nombre=$1 tipo=$2 sugerido=$3 valor carpeta
    if ! valor=$(valor_de "$nombre"); then
        error "Falta la variable $nombre."
        arreglo "printf '\\n$nombre=$sugerido\\n' >> .env"
        return
    fi
    if [ -z "$valor" ]; then
        error "La variable $nombre está vacía."
        arreglo "edita el .env (nano .env) y déjala así: $nombre=$sugerido"
        return
    fi
    if [[ "$valor" =~ ^[[:space:]] || "$valor" =~ [[:space:]]$ || "$valor" == \"* || "$valor" == \'* ]]; then
        error "$nombre='$valor': el valor tiene espacios o comillas de más (ver el punto 2)."
        return
    fi
    case $tipo in
        ejecutable)
            if [ -f "$valor" ] && [ -x "$valor" ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: el programa no existe o no tiene permiso de ejecución."; arreglo "make"; fi ;;
        archivo)
            if [ -f "$valor" ] && [ -r "$valor" ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: el archivo no existe o no se puede leer."; arreglo "revisa la ruta (ls -l $valor) o recupéralo con git checkout -- $valor"; fi ;;
        indice)
            if [ -f "$valor" ] && [ -s "$valor" ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: el archivo no existe o está vacío."; arreglo "créalo con la opción 8 del menú (Crear índice invertido)."; fi ;;
        carpeta)
            if [ -d "$valor" ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: la carpeta no existe."; arreglo "revisa la ruta (ls -ld $valor)"; fi ;;
        carpeta_de)
            carpeta=$(dirname "$valor")
            if [ -d "$carpeta" ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: no existe la carpeta $carpeta."; arreglo "mkdir -p $carpeta"; fi ;;
        entero)
            if [[ "$valor" =~ ^[0-9]{1,9}$ ]] && [ "$valor" -gt 0 ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: debe ser un entero positivo."; arreglo "edita el .env (nano .env) y déjala así: $nombre=$sugerido"; fi ;;
        threads)
            if [[ "$valor" =~ ^[0-9]{1,3}$ ]] && [ "$valor" -ge 1 ] && [ "$valor" -le 256 ]; then ok "$nombre=$valor"
            else error "$nombre=$valor: debe ser un entero entre 1 y 256."; arreglo "edita el .env (nano .env) y déjala así: $nombre=$sugerido"; fi ;;
        texto)
            ok "$nombre=$valor" ;;
    esac
}

echo "  Sistema (entregas 1 a 3):"
revisar USER_FILE           archivo    data/USUARIOS.txt
revisar PROFILE_FILE        archivo    data/PERFILES.txt
revisar USER_ADMIN_PROGRAM  ejecutable ./bin/user_admin
revisar MULTI_PROGRAM       ejecutable ./bin/matrix_multiplier
revisar PALINDROMO_PROGRAM  ejecutable ./bin/palindromo
revisar FX_PROGRAM          ejecutable ./bin/funcion_fx
revisar CONTEO_PROGRAM      ejecutable ./bin/conteo
revisar GAME_PROGRAM        ejecutable ./bin/game
revisar INDICE_PROGRAM      ejecutable ./bin/indice_invertido
revisar LIBROS_DIR          carpeta    data/LIBROS
revisar MAPA_LIBROS_FILE    indice     data/mapa_libros.txt
revisar INDICE_FILE         indice     data/indice_invertido.idx
revisar N_THREADS           threads    4
echo "  Buscador SistOpe (entrega 4, problema 1):"
revisar PATH_BUSCADOR          ejecutable ./bin/buscador
revisar PATH_CACHE             ejecutable ./bin/cache
revisar PATH_MOTOR_BUSQUEDA    ejecutable ./bin/motor_busqueda
revisar CACHE_SIZE             entero     3
revisar TOPK                   entero     3
revisar PATH_LOG_BUSCADOR      carpeta_de data/log_buscador.jsonl
revisar PATH_ANALISIS_BUSCADOR archivo    python/analisis_buscador.py
revisar PATH_GRAFICOS_BUSCADOR texto      resultados/graficos_buscador
# Problema 2: agregar aquí sus variables, por ejemplo:  revisar PATH_LOG_JUEGO archivo game_log.txt
echo

# ----------------------------------------------------------------------------------------------
echo "4. Variables exportadas en la terminal"
# ----------------------------------------------------------------------------------------------
exportadas=0
for nombre in USER_FILE PROFILE_FILE INDICE_FILE MAPA_LIBROS_FILE N_THREADS PATH_BUSCADOR PATH_CACHE \
              PATH_MOTOR_BUSQUEDA CACHE_SIZE TOPK PATH_LOG_BUSCADOR PATH_ANALISIS_BUSCADOR PATH_GRAFICOS_BUSCADOR; do
    if [ -n "${!nombre+x}" ]; then
        aviso "Tienes exportada $nombre=${!nombre} en esta terminal, pero el sistema NO la usa: solo lee el .env."
        exportadas=1
    fi
done
if [ $exportadas -eq 1 ]; then
    arreglo "cambia el valor en el .env; para quitar la variable de la terminal: unset NOMBRE"
else
    ok "Ninguna variable del sistema está exportada en la terminal (bien: se usan las del .env)."
fi
echo

# ----------------------------------------------------------------------------------------------
if [ $errores -eq 0 ]; then
    echo "Resultado: el .env está bien ($avisos aviso(s))."
    exit 0
fi
echo "Resultado: $errores error(es) y $avisos aviso(s). Corrígelos y ejecuta de nuevo este script."
exit 1
