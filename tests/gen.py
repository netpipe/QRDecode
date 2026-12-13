import qrcode, json, os
S = os.path.dirname(os.path.abspath(__file__)) + "/img/"
os.makedirs(S, exist_ok=True)
EC = {'L': qrcode.constants.ERROR_CORRECT_L, 'M': qrcode.constants.ERROR_CORRECT_M,
      'Q': qrcode.constants.ERROR_CORRECT_Q, 'H': qrcode.constants.ERROR_CORRECT_H}
cases = []
def make(name, text, ver, ec):
    q = qrcode.QRCode(version=ver, error_correction=EC[ec], box_size=6, border=4)
    q.add_data(text); q.make(fit=False)
    q.make_image(fill_color='black', back_color='white').convert('L').save(S + name + '.png')
    cases.append([name + '.png', text])
# byte mode across low versions, all EC levels (payload kept short enough for v1-H)
for v in [1, 2, 3, 4, 5, 6]:
    for ec in ['L', 'M', 'Q', 'H']:
        make('v%d%s' % (v, ec), 'EV%d%s' % (v, ec), v, ec)
# three encoding modes
make('num', '0123456789012345', 2, 'M')
make('alnum', 'HELLO EVOTE 2026 $/', 2, 'M')
make('byte', 'https://example.org/p?x=1', 2, 'M')
# higher versions (exercise the generic fallback path)
for v in [7, 10, 15, 25]:
    make('hv%d' % v, 'X' * (v * 4), v, 'M')
json.dump(cases, open(S + 'cases.json', 'w'))
print(len(cases), 'images')
