"""Add the IKEA OTA partition size option to an installed ESP32 Arduino core."""
import argparse
from pathlib import Path

p = argparse.ArgumentParser()
p.add_argument('core', type=Path, help='Directory containing the installed ESP32 boards.txt')
core = p.parse_args().core.resolve()
assert (core / 'boards.txt').is_file(), 'ESP32 core directory not found'
assert (core / 'tools/partitions/min_spiffs.csv').is_file(), 'Required partition definition not found'
path = core / 'boards.local.txt'
text = path.read_text(encoding='utf-8') if path.exists() else ''
if '# BEGIN IKEA PIXEL CLOCK' not in text:
    text += '''
# BEGIN IKEA PIXEL CLOCK
XIAO_ESP32C6.menu.PartitionScheme.ikea_clock=IKEA Clock (2 x 1920 KB OTA)
XIAO_ESP32C6.menu.PartitionScheme.ikea_clock.build.partitions=min_spiffs
XIAO_ESP32C6.menu.PartitionScheme.ikea_clock.upload.maximum_size=1966080
# END IKEA PIXEL CLOCK
'''
    path.write_text(text, encoding='utf-8')
print('IKEA partition option installed. Restart Arduino IDE to reload the board options.')
