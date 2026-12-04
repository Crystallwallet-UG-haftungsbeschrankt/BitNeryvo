import argparse
import json
from .core import inspect_candidate

parser = argparse.ArgumentParser(description='Offline RC5 activation candidate inspection; no USB access')
parser.add_argument('package')
args = parser.parse_args()
print(json.dumps(inspect_candidate(args.package), sort_keys=True))
