"""Exploratory precision sweep. Generates a separate single-precision C translation;
never replaces pb24.c and never promotes it. Float arithmetic changes are measured."""
import re,sys,pathlib
s=pathlib.Path(sys.argv[1]).read_text()
s=re.sub(r'\b(sin|cos|pow|sqrt|exp|expm1|tanh|floor|ceil)\s*\(',lambda m:m[1]+'f(',s)
s=re.sub(r'(?<![A-Za-z0-9_.])((?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?|\d+[eE][+-]?\d+)(?![A-Za-z0-9_.])',r'\1f',s)
pathlib.Path(sys.argv[2]).write_text(s)
