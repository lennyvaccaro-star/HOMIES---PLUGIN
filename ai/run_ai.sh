#!/usr/bin/env bash
# Chaque ligne : <modèle> <fichier d'entrée> <transposition en demi-tons> <nom de sortie>
# Arrangement gospel : hommes sur la mélodie et la quinte, femmes une octave au-dessus
# (mélodie, tierce, quinte). Plus une version unisson pour le gang vocal.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SVC="$ROOT/ext/so-vits-svc/so-vits-svc-4.1-Stable"
OUT="$ROOT/ai/out"
mkdir -p "$OUT" "$SVC/raw" "$SVC/results"
cp "$ROOT"/ai/inputs/*.wav "$SVC/raw/"

JOBS="
male-1   lead.wav   0  men_lead_1
male-2   lead.wav   0  men_lead_2
male-3   fifth.wav  0  men_fifth
female-1 third.wav  12 women_third_1
female-4 third.wav  12 women_third_2
female-2 lead.wav   12 women_lead
female-3 fifth.wav  12 women_fifth
male-3   lead.wav   0  gang_men_3
female-1 lead.wav   12 gang_women_1
female-3 lead.wav   12 gang_women_3
female-4 lead.wav   12 gang_women_4
"

cd "$SVC"
echo "$JOBS" | while read -r model input trans name; do
  [ -z "${model:-}" ] && continue
  spk=$(python -c "import json;print(list(json.load(open('$ROOT/ext/models/$model/config.json'))['spk'])[0])")
  echo "=== $name : $model ($spk) <- $input, $trans demi-tons"
  rm -f results/*
  python inference_main.py \
    -c "$ROOT/ext/models/$model/config.json" \
    -m "$ROOT/ext/models/$model/model.pth" \
    -n "$input" -t "$trans" -s "$spk" -f0p pm -wf wav -d cpu
  f=$(ls results/*.wav | head -1)
  cp "$f" "$OUT/$name.wav"
done
ls -la "$OUT"
