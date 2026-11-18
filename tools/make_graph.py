#!/usr/bin/env python3
"""src/ 폴더의 C++ 소스를 읽어 파일·타입·관계 그래프(JSON)를 만들고 docs/code-graph.html에 넣는다.

사용법: python3 tools/make_graph.py
관계 종류
  defines  : 파일 → 그 파일에 정의된 타입
  includes : 파일 → #include 한 파일
  inherits : 파생 타입 → 부모 타입
  owns     : 타입 → 값이나 unique_ptr로 가진 멤버 타입
  uses     : 타입 → 참조·매개변수·구현에서 쓰는 타입
"""
import json, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src')
TEMPLATE = os.path.join(ROOT, 'tools', 'graph_template.html')
OUT = os.path.join(ROOT, 'docs', 'code-graph.html')

TYPE_RE = re.compile(r'^(class|struct|enum class|enum)\s+(\w+)(\s+final)?\s*(?::\s*(?:public\s+)?([\w:]+))?\s*(\{|$)', re.M)
INCLUDE_RE = re.compile(r'#include\s+"([^"]+)"')
METHOD_RE = re.compile(r'^[\w:<>,\s\*&]*?\b(\w+)::(~?\w+)\s*\(', re.M)


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


def strip_comments(code):
    code = re.sub(r'/\*.*?\*/', '', code, flags=re.S)
    code = re.sub(r'R"\((.*?)\)"', '""', code, flags=re.S)
    code = re.sub(r'"(?:\\.|[^"\\])*"', '""', code)
    return re.sub(r'//[^\n]*', '', code)


def block_from(code, start):
    """code[start]이 '{' 일 때 짝이 맞는 '}'까지의 본문"""
    depth = 0
    for i in range(start, len(code)):
        if code[i] == '{':
            depth += 1
        elif code[i] == '}':
            depth -= 1
            if depth == 0:
                return code[start + 1:i]
    return code[start + 1:]


def leading_comment(raw, pos):
    lines = raw[:pos].rstrip('\n').split('\n')
    out = []
    for line in reversed(lines):
        s = line.strip()
        if s.startswith('//'):
            out.append(s[2:].strip())
        else:
            break
    return ' '.join(reversed(out))


def main():
    files = []
    for d, _, fs in os.walk(SRC):
        for f in sorted(fs):
            if f.endswith(('.h', '.cpp')):
                files.append(os.path.relpath(os.path.join(d, f), SRC).replace(os.sep, '/'))
    files.sort()

    nodes, edges = {}, set()
    bodies = {}     # type id → 본문(헤더)
    impl = {}       # type id → .cpp 구현 본문 모음

    for rel in files:
        raw = read(os.path.join(SRC, rel))
        module = rel.split('/')[0]
        nodes[rel] = dict(id=rel, label=os.path.basename(rel), kind='file', module=module,
                          lines=raw.count('\n') + 1)
        for inc in INCLUDE_RE.findall(raw):
            if inc in files or os.path.exists(os.path.join(SRC, inc)):
                edges.add((rel, inc, 'includes'))

        code = strip_comments(raw)
        for m in TYPE_RE.finditer(code):
            kind, name, base = m.group(1), m.group(2), m.group(4)
            if kind.startswith('enum'):
                base = None  # enum의 ': int'는 상속이 아님
            line_start = code.rfind('\n', 0, m.start()) + 1
            if m.start() != line_start:
                continue  # 들여쓰기된(중첩) 타입은 건너뜀
            brace = code.find('{', m.end() - 1)
            if brace == -1 or ';' in code[m.end() - 1:brace]:
                continue  # 전방 선언
            tid = 'T:' + name
            raw_pos = raw.find(m.group(0).split('{')[0].strip())
            desc = leading_comment(raw, raw_pos) if raw_pos >= 0 else ''
            if not desc and raw_pos >= 0:
                line_end = raw.find('\n', raw_pos)
                tail = raw[raw_pos:line_end]
                if '//' in tail:
                    desc = tail.split('//', 1)[1].strip()
            nodes[tid] = dict(id=tid, label=name, kind={'enum class': 'enum'}.get(kind, kind),
                              module=module, file=rel, desc=desc)
            edges.add((rel, tid, 'defines'))
            bodies[tid] = block_from(code, brace)
            if base:
                edges.add((tid, 'T:' + base, 'inherits'))

    type_names = {n['label'] for n in nodes.values() if n['kind'] != 'file'}

    # .cpp의 Type::method(...) { ... } 구현 본문을 그 타입에 모은다
    for rel in files:
        if not rel.endswith('.cpp'):
            continue
        code = strip_comments(read(os.path.join(SRC, rel)))
        for m in METHOD_RE.finditer(code):
            owner = m.group(1)
            if owner not in type_names:
                continue
            brace = code.find('{', m.end())
            semi = code.find(';', m.end())
            if brace == -1 or (semi != -1 and semi < brace and ':' not in code[m.end():semi]):
                continue
            impl.setdefault('T:' + owner, []).append(block_from(code, brace))

    word = lambda n: re.compile(r'\b' + re.escape(n) + r'\b')
    patterns = {n: word(n) for n in type_names}

    for tid, body in bodies.items():
        me = nodes[tid]['label']
        owned = set()
        for line in body.split('\n'):
            s = line.strip()
            if not s.endswith(';') or '(' in s or ')' in s or s.startswith(('using', 'friend', 'return', 'static constexpr')):
                continue
            for n, p in patterns.items():
                if n != me and re.search(r'\b' + n + r'\b(?!::)', s):
                    is_ref = re.search(r'\b' + n + r'\s*&', s) is not None
                    if not is_ref:
                        owned.add(n)
        for n in owned:
            edges.add((tid, 'T:' + n, 'owns'))
        text = body + '\n'.join(impl.get(tid, []))
        for n, p in patterns.items():
            if n == me or n in owned:
                continue
            if p.search(text) and (tid, 'T:' + n, 'inherits') not in edges:
                edges.add((tid, 'T:' + n, 'uses'))

    edges = sorted(e for e in edges if e[0] in nodes and e[1] in nodes)
    degree = {k: 0 for k in nodes}
    for s, t, _ in edges:
        degree[s] += 1
        degree[t] += 1
    for k, n in nodes.items():
        n['degree'] = degree[k]
        n['group'] = n['module']

    data = dict(nodes=list(nodes.values()),
                edges=[dict(source=s, target=t, type=ty) for s, t, ty in edges])
    template = read(TEMPLATE)
    d3_path = os.path.join(ROOT, 'tools', 'd3.min.js')
    if os.path.exists(d3_path):
        # 인터넷 없이도 열리도록 d3를 HTML 안에 넣는다
        template = template.replace(
            '<script src="https://cdnjs.cloudflare.com/ajax/libs/d3/7.8.5/d3.min.js"></script>',
            '<script>' + read(d3_path) + '</script>')
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', encoding='utf-8') as f:
        f.write(template.replace('/*__DATA__*/null', json.dumps(data, ensure_ascii=False)))
    types = [n for n in nodes.values() if n['kind'] != 'file']
    print(f'파일 {len(files)}개, 타입 {len(types)}개, 관계 {len(edges)}개 → {os.path.relpath(OUT, ROOT)}')


if __name__ == '__main__':
    sys.exit(main())
