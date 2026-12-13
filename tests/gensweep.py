import qrcode, json, os, random
S = os.path.dirname(os.path.abspath(__file__)) + "/sweep/"
os.makedirs(S, exist_ok=True)
EC = {'L': qrcode.constants.ERROR_CORRECT_L, 'M': qrcode.constants.ERROR_CORRECT_M,
      'Q': qrcode.constants.ERROR_CORRECT_Q, 'H': qrcode.constants.ERROR_CORRECT_H}
random.seed(11)
cases = []
alpha = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 $%*+-./:"
def make(name, text, ecl):
    q = qrcode.QRCode(error_correction=EC[ecl], border=4, box_size=3)
    q.add_data(text)
    try: q.make(fit=True)
    except Exception: return
    q.make_image(fill_color='black', back_color='white').convert('L').save(S + name + '.png')
    cases.append([name + '.png', text, q.version])
# every version band, each EC level, byte + alphanumeric + numeric payloads sized to land in that band
targets = [(7, 40), (10, 80), (13, 140), (15, 200), (20, 500), (25, 900), (30, 1200), (35, 1500), (40, 2000)]
for approx_v, nbytes in targets:
    for ecl in ['L', 'M', 'Q', 'H']:
        # byte payload (the wallet-file case)
        txt = ''.join(random.choice("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") for _ in range(nbytes))
        make('byte_v%d_%s' % (approx_v, ecl), txt, ecl)
# a few alphanumeric and numeric at mid versions
for ecl in ['L', 'H']:
    make('alnum_%s' % ecl, ''.join(random.choice(alpha) for _ in range(300)), ecl)
    make('num_%s' % ecl, ''.join(random.choice("0123456789") for _ in range(400)), ecl)
json.dump(cases, open(S + 'cases.json', 'w'))
print(len(cases), 'images, versions', sorted(set(c[2] for c in cases)))
