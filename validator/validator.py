import json
import sys
from jsonschema import validate, ValidationError


def load_json(filepath):
    try:
        with open(filepath, "r", encoding="utf-8") as f:
            return json.load(f)
    except FileNotFoundError:
        print(f"❌ Fichier '{filepath}' introuvable.")
        sys.exit(1)
    except json.JSONDecodeError as e:
        print(f"❌ Syntaxe JSON invalide dans '{filepath}' : {e}")
        sys.exit(1)


def print_summary(data):
    print("\n─── Résumé des données ESP32 ───────────────────────")
    print(f"  Identifiant  : {data['info']['ident']}")
    print(f"  Utilisateur  : {data['info']['user']}")
    print(f"  Température  : {data['status']['temperature']} °C")
    print(f"  Lumière      : {data['status']['light']}")
    print(f"  Incendie     : {'OUI ⚠️' if data['status']['fire'] else 'Non'}")
    print(f"  WiFi SSID    : {data['net']['ssid']}")
    print(f"  IP           : {data['net']['ip']}")
    print(f"  Uptime       : {data['net']['uptime']}")
    print("────────────────────────────────────────────────────")


if __name__ == "__main__":

    data_file   = sys.argv[1] if len(sys.argv) > 1 else "esp_data.json"
    schema_file = "schema.json"

    print(f"\n🔍 Validation de '{data_file}'")
    print("────────────────────────────────────────────────────")
    data   = load_json(data_file)
    schema = load_json(schema_file)

    try:
        validate(instance=data, schema=schema)
        print("✅ JSON valide ! Conforme au schéma ESP32.")
        print_summary(data)
        sys.exit(0)
    except ValidationError as e:
        print(f"❌ JSON invalide !")
        print(f"   Champ     : {' -> '.join(str(p) for p in e.absolute_path) or 'racine'}")
        print(f"   Problème  : {e.message}")
        sys.exit(1)