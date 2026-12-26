"""Serve the actual built static site on a private ephemeral port for QA."""
import contextlib
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import shutil
import threading

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / 'build' / 'web'
TESTS = ROOT / 'web' / 'tests'


class Site(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map, '.mjs': 'text/javascript',
                      '.wasm': 'application/wasm', '.webmanifest': 'application/manifest+json'}

    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(BUILD), **kwargs)

    def log_message(self, *_):
        pass

    def translate_path(self, path):
        # Keep test entry points out of the distribution.
        name = path.split('?')[0]
        if name in ('/frame.html', '/src/probe.js'):
            return str(TESTS / ('frame.html' if name.endswith('html') else 'frame.js'))
        if name == '/onefile.html':
            return str(BUILD.parent / 'The-Pearl.html')
        return super().translate_path(path)


@contextlib.contextmanager
def chromium(swiftshader=False, executable=None):
    if not (BUILD / 'index.html').exists():
        raise SystemExit('Run npm run build before testing the site')
    with ThreadingHTTPServer(('127.0.0.1', 0), Site) as server, sync_playwright() as p:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        flags = ['--disable-dev-shm-usage']
        if swiftshader:
            flags.extend(['--enable-unsafe-swiftshader', '--enable-features=Vulkan',
                          '--use-vulkan=swiftshader', '--enable-unsafe-webgpu', '--use-angle=swiftshader'])
        browser = p.chromium.launch(
            executable_path=executable or shutil.which('chromium'), headless=True, args=flags)
        try:
            yield browser, f'http://127.0.0.1:{server.server_port}'
        finally:
            browser.close()
            server.shutdown()
