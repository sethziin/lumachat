"""Downloads original, public emote files solely for the decoder tests."""
from pathlib import Path
import concurrent.futures
import struct
import urllib.request

destination = Path(__file__).parent / 'fixtures'
destination.mkdir(exist_ok=True)
urls = {
    'twitch-static': 'https://static-cdn.jtvnw.net/emoticons/v2/25/default/dark/2.0',
    'twitch-sample': 'https://static-cdn.jtvnw.net/emoticons/v2/emotesv2_421f84110f484ad2a481d8d17a4677ea/default/dark/2.0',
    '7tv-animated': 'https://cdn.7tv.app/emote/01FHPDFPMG000DWASEV07BSCYM/2x.webp',
    'bttv-static': 'https://cdn.betterttv.net/emote/54fa8f1401e468494b85b537/2x.webp',
    'bttv-animated': 'https://cdn.betterttv.net/emote/566ca38765dbbdab32ec0560/2x.webp',
    'bttv-gif': 'https://cdn.betterttv.net/emote/566ca38765dbbdab32ec0560/2x.gif',
    'ffz-animated': 'https://cdn.frankerfacez.com/emote/723102/animated/2.webp',
    'ffz-modifier': 'https://cdn.frankerfacez.com/emote/720508/2',
}

def download(item):
    name, url = item
    path = destination / (name + '.bin')
    if not path.exists():
        with urllib.request.urlopen(url, timeout=30) as response:
            data = response.read(12 * 1024 * 1024 + 1)
        if len(data) > 12 * 1024 * 1024:
            raise ValueError('Fixture exceeds size limit')
        path.write_bytes(data)
    print(name, path.stat().st_size)

with concurrent.futures.ThreadPoolExecutor(max_workers=4) as executor:
    list(executor.map(download, urls.items()))

# Four tiny GIF patches deliberately exercise background/previous disposal.
def frame(left, top, width, height, color, disposal):
    codes = []
    for _ in range(width * height):
        codes.extend([4, color])
    codes.append(5)
    accumulator = bits = 0
    data = bytearray()
    for code in codes:
        accumulator |= code << bits
        bits += 3
        while bits >= 8:
            data.append(accumulator & 255)
            accumulator >>= 8
            bits -= 8
    if bits:
        data.append(accumulator)
    return (bytes([0x21, 0xF9, 4, (disposal << 2) | 1, 2, 0, 0, 0])
            + b',' + struct.pack('<HHHHB', left, top, width, height, 0)
            + bytes([2, len(data)]) + data + b'\x00')

gif = (b'GIF89a' + struct.pack('<HHBBB', 2, 2, 0xF1, 0, 0)
       + bytes([0, 0, 0, 255, 0, 0, 0, 0, 255, 0, 255, 0]))
gif += (frame(0, 0, 2, 2, 1, 1) + frame(0, 0, 1, 1, 2, 2)
        + frame(0, 1, 1, 1, 3, 3) + frame(1, 0, 1, 1, 2, 1) + b';')
(destination / 'gif-disposal.bin').write_bytes(gif)
