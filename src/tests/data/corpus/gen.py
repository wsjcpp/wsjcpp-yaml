#!/usr/bin/env python3
"""The files of pyyaml/: what PyYAML writes with the defaults of yaml.dump — exactly the files a
program gets from python, which the library has to read. Run it in this directory:
    python3 gen.py
The other two directories are written by hand."""
import hashlib
import os

import yaml

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'pyyaml')


fixed = os.path.join(os.path.dirname(os.path.dirname(out)), 'fixed', 'pyyaml')  # src/tests/data/fixed


def dump(name, data):
    """the file is written to pyyaml/ — unless it already works and lies in ../fixed/pyyaml"""
    if os.path.exists(os.path.join(fixed, name)):
        return
    with open(os.path.join(out, name), 'w', encoding='utf-8') as f:
        f.write(yaml.dump(data))


dump('escapes.yml', {
    'dq': 'a "quoted" value, a tab\there, a back\\slash',
    'uni': 'пробаprobe Grüße 日本',
    'ctrl': 'line1\nline2\x01end',
    'path_win': 'C:\\dir\\file.txt',
    'backslash_end': 'value\\',
    'key with space': 1,
    'ключ': 'значение',
})
dump('longkey.yml', {
    'k' * 130: 'value',
    '/home/user/project/' + 'x' * 110: {'host': '127.0.0.1', 'port': 4319},
})
dump('wrapped.yml', {
    'plain': ' '.join('word%d' % i for i in range(30)),
    'quoted': 'some text with: colon and spaces ' * 6,
    'dq_with_hash': 'abc # not a comment ' * 5,
    'single': "it's a long text with an apostrophe " * 5,
    'dq_long': 'a "quoted" long value that has to be wrapped by the writer ' * 4,
})
dump('singlequote.yml', {
    'one': "it's", 'many': "it's a ''quoted'' value", 'empty': '', 'looks_null': 'null',
    'looks_num': '123', 'looks_bool': 'true', 'dash': '- item', 'hash': 'a#b', 'colon': 'a: b',
    'tab': 'a\tb', 'tilde': '~', 'yes': 'yes', 'on': 'on',
})
config = {
    'bo_version': 'v0.2.2',
    'workdirs': {
        '/home/user/develop/bo': {
            'servers': {'base': {
                'host': '127.0.0.1', 'port': 4319, 'target_dir': '/var/bo-projects/bo',
                'cache_path': '/home/user/.bo-by-sea5kg/' + hashlib.md5(b'x').hexdigest() + '.sqlite',
                'tls_impl': 'openssl',
                'tls_fingerprint': '2e61d2f2fa1ca187798fdc85662a02b3d5cb33345588b7158e1a1d840d46fe94'}},
            'ignore': ['*.o', '*.tmp', 'build/', '!keep.txt', '[abc]*.log', 'a\\*b', "it's*"],
            'commands': ['make -j8', 'echo "hello world"', 'cd build && ./run: debug #x', 'C:\\Windows\\System32'],
        },
        'C:\\Users\\sea\\proj': {'servers': {}, 'ignore': []},
    },
}
dump('config.yml', config)
dump('scalars.yml', {
    'url': 'http://host:8080/path', 'time': '12:30', 'win_path': 'C:\\Users\\x', 'neg': -5,
    'float': 1.5, 'big': 12345678901234567890, 'hex': 0x1F, 'octal': 0o17, 'exp': 1e3,
    'none': None, 'true': True, 'false': False, 'yes_str': 'yes', 'empty_list': [], 'empty_map': {},
    'nested': {'a': {'b': {'c': [1, 'two', None, {'d': 'e'}]}}},
})

# the same config with the keys of the directories in double quotes (what a hand could make
# of it)
text = yaml.dump(config, width=float('inf'))
lines = []
for line in text.split('\n'):
    if (line.startswith('  /') or line.startswith('  C:')) and line.endswith(':'):
        key = line[2:-1]
        key = '"' + key.replace('\\', '\\\\') + '"' if '\\' in key else '"' + key + '"'
        line = '  ' + key + ':'
    lines.append(line)
for _name, _text in (('config_quoted.yml', '\n'.join(lines)), ('bom.yml', '\ufeff' + yaml.dump(config))):
    if not os.path.exists(os.path.join(fixed, _name)):
        with open(os.path.join(out, _name), 'w', encoding='utf-8') as f:
            f.write(_text)

# the same with a BOM in front (what some editors on windows add)
with open(os.path.join(out, 'bom.yml'), 'w', encoding='utf-8') as f:
    f.write('\ufeff' + yaml.dump(config))


# the snapshot of the client as bo_yaml writes it (yamlToString): every key in double quotes
def quote(s):
    r = '"'
    for ch in s:
        if ch == '\\':
            r += '\\\\'
        elif ch == '"':
            r += '\\"'
        elif ch == '\n':
            r += '\\n'
        elif ch == '\t':
            r += '\\t'
        else:
            r += ch
    return r + '"'


# the snapshot of the client of bo as it writes it (every key in double quotes) — a small one
def snapshot(n, name):
    lines = []
    for i in range(n):
        lines.append(quote('src/dir%d/file_%d.cpp' % (i % 97, i)) + ':\n')
        lines.append('  "last_modify": %d.%09d\n' % (1700000000 + i, i % 1000000000))
        lines.append('  "last_modify_formatted": "2023-11-14 22:13:%02d"\n' % (i % 60))
        lines.append('  "md5": "%032x"\n' % i)
        lines.append('  "required_sync": "UPDATE"\n')
        lines.append('  "size": %d\n' % i)
        lines.append('  "version": 1\n')
        lines.append('  "mode": 420\n')
    if not os.path.exists(os.path.join(fixed, name)):
        with open(os.path.join(out, name), 'w') as f:
            f.write(''.join(lines))


snapshot(3, 'snapshot_small.yml')
print('the files of', out, '(the ones that are not in ../fixed/pyyaml) are rewritten')
