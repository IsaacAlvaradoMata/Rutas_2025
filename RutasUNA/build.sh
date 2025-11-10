#!/bin/bash

# Salir si algo falla
set -e

# Posicionarse en el directorio del script
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

echo "🔍 Buscando qmake..."
QMAKE_PATH="$(brew --prefix qt)/bin/qmake"

# Verificar que qmake exista
if [ ! -f "$QMAKE_PATH" ]; then
  echo "❌ No se encontró qmake en Homebrew. ¿Seguro que Qt está instalado?"
  exit 1
fi

echo "✅ Usando qmake en: $QMAKE_PATH"

# Generar Makefile
echo "📄 Generando Makefile desde RutasUNA.pro..."
"$QMAKE_PATH" "$SCRIPT_DIR/RutasUNA.pro"


# Compilar
echo "🔨 Compilando..."
make

# Permitir ejecución
chmod +x RutasUNA

# Ejecutar
echo "🚀 Ejecutando aplicación..."
./RutasUNA
