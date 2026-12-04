# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Lossless 3-byte glyph metrics. Original glyph headers remain test oracle."""
from pathlib import Path
import hashlib
import json
import re

HERE=Path(__file__).resolve().parent


def generate():
    text=(HERE/'bw_premium_assets.h').read_text()
    output=['/* Generated losslessly by pack_glyph_metrics.py; no pixel changes. */',
            '#ifndef BW_PACKED_GLYPH_METRICS_H','#define BW_PACKED_GLYPH_METRICS_H']
    report={}
    for size in (12,15,18,24):
        body=re.search(r'bw_visual_font_'+str(size)+r'_glyphs\[[^]]*\]\s*=\s*\{(.*?)\};',text,re.S)[1]
        glyphs=[[int(x,0) for x in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+',r)] for r in re.findall(r'\{([^}]+)\}',body)]
        assert len(glyphs)==102
        encoded=bytearray();offset=0
        for original,width,advance,left,top,height in glyphs:
            assert original==offset and all(0<=v<=31 for v in (width,advance,top,height)) and -3<=left<=0
            word=width|(advance<<5)|(top<<10)|(height<<15)|((-left)<<20)
            encoded+=word.to_bytes(3,'little')
            decoded=(word&31,(word>>5)&31,-((word>>20)&3),(word>>10)&31,(word>>15)&31)
            assert decoded==(width,advance,left,top,height)
            offset+=(width*height+7)//8
        output.append(f'static const uint8_t bw_font_metrics_{size}[306] = {{')
        output.extend('    '+','.join(str(v) for v in encoded[i:i+24])+',' for i in range(0,len(encoded),24))
        output.append('};')
        report[str(size)]=dict(glyphs=102,original_arm_bytes=816,packed_bytes=len(encoded),
                               all_fields_exact=True,all_offsets_reconstruct_exact=True)
    output.append('#endif\n')
    (HERE/'bw_packed_glyph_metrics.h').write_text('\n'.join(output))
    report['source_sha256']=hashlib.sha256(text.encode()).hexdigest()
    report['table_bytes_saved']=2040
    (HERE/'glyph-metrics-report.json').write_text(json.dumps(report,indent=2)+'\n')


if __name__=='__main__':generate()
