#!/usr/bin/env python3
"""Streams one blob of a container registry to stdout with parallel range requests.  blob.py REPO DIGEST SIZE, token in REG_TOKEN."""
import concurrent.futures as cf
import os
import sys
import time
import urllib.request

repo, digest, size = sys.argv[1], sys.argv[2], int(sys.argv[3])
CH, N = 32 << 20, 10


def url():
    # the registry answers with a redirect to a signed storage address
    r = urllib.request.Request('https://ghcr.io/v2/%s/blobs/%s' % (repo, digest), headers={'Authorization': 'Bearer ' + os.environ['REG_TOKEN'], 'Range': 'bytes=0-0'})

    class Keep(urllib.request.HTTPRedirectHandler):
        def redirect_request(self, req, fp, code, msg, headers, newurl):
            raise urllib.error.HTTPError(newurl, code, 'moved', headers, fp)
    try:
        urllib.request.build_opener(Keep).open(r)
        return None
    except urllib.error.HTTPError as e:
        if e.code in (301, 302, 303, 307, 308):
            return e.headers['Location']
        raise


state = dict(u=url(), t=time.time())


def part(i):
    a, b = i * CH, min(size, (i + 1) * CH) - 1
    for k in range(6):
        try:
            if time.time() - state['t'] > 240:
                state.update(u=url(), t=time.time())
            q = urllib.request.Request(state['u'], headers={'Range': 'bytes=%d-%d' % (a, b)})
            d = urllib.request.urlopen(q, timeout=60).read()
            if len(d) == b - a + 1:
                return d
        except Exception as e:
            sys.stderr.write('part %d retry %d %s\n' % (i, k, type(e).__name__))
            time.sleep(1 + 2 * k)
            state.update(u=url(), t=time.time())
    raise SystemExit('download failed')


n = (size + CH - 1) // CH
with cf.ThreadPoolExecutor(N) as ex:
    pend = {}
    nxt = 0
    for i in range(n):
        while nxt < n and nxt < i + N + 4:
            pend[nxt] = ex.submit(part, nxt)
            nxt += 1
        sys.stdout.buffer.write(pend.pop(i).result())
