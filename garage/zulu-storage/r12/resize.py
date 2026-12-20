from pathlib import Path
import sys
w=Path(sys.argv[1]);r,c=sys.argv[2:4]
p=w/'port/boost.h';s=p.read_text()
s=s.replace('#define R11_READER_BYTES 24576u','#define R11_READER_BYTES '+r+'u').replace('#define R11_CAPTURE4_BYTES 49152u','#define R11_CAPTURE4_BYTES '+c+'u')
s=s.replace('R11_READER_BYTES != 24576u)', 'R11_READER_BYTES != 24576u && R11_READER_BYTES != 26624u && R11_READER_BYTES != 28672u)').replace('R11_CAPTURE4_BYTES != 49152u)', 'R11_CAPTURE4_BYTES != 49152u && R11_CAPTURE4_BYTES != 53248u && R11_CAPTURE4_BYTES != 57344u)')
p.write_text(s)
p=w/'port/boost.c';s=p.read_text().replace('cap!=24576u&&cap!=32768u&&cap!=49152u','cap!=24576u&&cap!=26624u&&cap!=28672u&&cap!=32768u&&cap!=49152u&&cap!=53248u&&cap!=57344u');p.write_text(s)
