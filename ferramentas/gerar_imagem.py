# Converte a arte do jogo para o formato da tela inicial (320x240, cor 16 bits do PS2)
import numpy as np
from PIL import Image
im = np.asarray(Image.open('ART/SLUS_999.99_BG.png').convert('RGB').resize((320, 240), Image.LANCZOS)).astype(np.uint16)
px = (1 << 15) | ((im[..., 2] >> 3) << 10) | ((im[..., 1] >> 3) << 5) | (im[..., 0] >> 3)
open('imagens/CAPA.RAW', 'wb').write(px.astype('<u2').tobytes())
