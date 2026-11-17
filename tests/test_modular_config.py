"""Exercise the real C parser independently of the FreeRTOS scheduler."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class ModularConfigTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = shutil.which(os.environ.get('CC', 'cc'))
        if not compiler:
            raise unittest.SkipTest('C compiler unavailable')
        cls.temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.temp.cleanup)
        directory = Path(cls.temp.name)
        harness = directory / 'parser.c'
        harness.write_text('''#include "config.h"
#include <stdio.h>
int main(int argc, char **argv) {
  AppConfig c; configDefaults(&c);
  int result = configParse(&c, argc, argv);
  if (result) return result;
  printf("%u %u %u %u %u %s %d\\n", c.duration, c.depth, c.stress,
         c.emergencyInterval, c.serviceUs, c.runId, c.policy);
  return 0;
}
''')
        cls.binary = directory / 'parser'
        subprocess.run([compiler, '-std=c11', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'src/modular'), str(harness),
                        str(ROOT / 'src/modular/config.c'), '-o', str(cls.binary)], check=True)

    def parse(self, *args):
        return subprocess.run([str(self.binary), *args], capture_output=True,
                              text=True, timeout=5)

    def test_defaults(self):
        result = self.parse()
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.strip(), '30 16 1 3000 0 run1 0')

    def test_numeric_boundaries(self):
        for option, low, high in [('--duration', 9, 3600), ('--telemetry-queue', 1, 256),
                                  ('--stress', 1, 1000), ('--service-us', 0, 1000000),
                                  ('--emergency-interval', 100, 3000)]:
            for value in (low, high):
                with self.subTest(option=option, value=value):
                    self.assertEqual(self.parse(option, str(value)).returncode, 0)
            for value in (str(low - 1), str(high + 1), '', '12x', '999999999999999999999999'):
                with self.subTest(option=option, value=value):
                    self.assertEqual(self.parse(option, value).returncode, 2)

    def test_policies(self):
        for index, policy in enumerate(('dynamic', 'static', 'equal', 'inverted')):
            result = self.parse('--policy', policy)
            self.assertEqual(result.returncode, 0)
            self.assertEqual(result.stdout.split()[-1], str(index))
        self.assertEqual(self.parse('--policy', 'unknown').returncode, 2)

    def test_identifiers_and_incomplete_options(self):
        self.assertEqual(self.parse('--run-id', 'A_1-test').returncode, 0)
        self.assertEqual(self.parse('--run-id', 'x' * 47).returncode, 0)
        for value in ('', 'x' * 48, 'a,b', 'a\nb', 'a b'):
            self.assertEqual(self.parse('--run-id', value).returncode, 2)
        for option in ('--duration', '--policy', '--stress', '--service-us',
                       '--telemetry-queue', '--emergency-interval', '--run-id', '--unknown'):
            self.assertEqual(self.parse(option).returncode, 2)

    def test_invalid_value_cannot_be_masked_by_later_value(self):
        self.assertEqual(self.parse('--duration', 'bad', '--duration', '9').returncode, 2)
