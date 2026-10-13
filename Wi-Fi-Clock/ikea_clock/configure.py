"""Generate local-only Wi-Fi/OTA configuration without echoing passwords."""
import getpass
import json
import secrets
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def write_config(root, config):
    header = '#pragma once\n' + ''.join(
        f'constexpr const char *{key} = {json.dumps(config[value], ensure_ascii=False)};\n'
        for key, value in [('WIFI_SSID', 'ssid'), ('WIFI_PASSWORD', 'wifi_password'),
                           ('OTA_USER', 'ota_user'), ('OTA_PASSWORD', 'ota_password')])
    (root / 'network_secrets.json').write_text(json.dumps(config, ensure_ascii=False, indent=2), encoding='utf-8')
    (root / 'WiFiSecrets.h').write_text(header, encoding='utf-8')

if __name__ == '__main__':
    if (ROOT / 'network_secrets.json').exists() or (ROOT / 'WiFiSecrets.h').exists():
        raise SystemExit('Local settings already exist; edit explicitly rather than overwriting.')
    ssid = input('Wi-Fi SSID: ').strip()
    if not ssid:
        raise SystemExit('SSID must not be empty.')
    write_config(ROOT, {'ssid': ssid, 'wifi_password': getpass.getpass('Wi-Fi password: '),
                        'ota_user': 'admin', 'ota_password': secrets.token_urlsafe(18)})
    print('Settings created. Admin password: network_secrets.json, ota_password field.')
