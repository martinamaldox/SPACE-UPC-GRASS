import sys
if sys.prefix == '/usr':
    sys.real_prefix = sys.prefix
    sys.prefix = sys.exec_prefix = '/home/martina/Desktop/space/1.simulacio_brass/src/install/brass_erc'
