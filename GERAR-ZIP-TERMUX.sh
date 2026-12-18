#!/data/data/com.termux/files/usr/bin/bash
set -e
pkg install -y zip
echo "Entre na pasta que CONTEM a pasta cubelandia."
echo "Exemplo: cd /storage/emulated/0/Download"
read -r -p "Pressione ENTER para continuar..."
if [ ! -d "cubelandia" ]; then
  echo "ERRO: nao encontrei a pasta cubelandia neste local."
  exit 1
fi
zip -r "CUBELANDIA-PS2-SOURCE.zip" "cubelandia"
echo "Pronto: $(pwd)/CUBELANDIA-PS2-SOURCE.zip"
