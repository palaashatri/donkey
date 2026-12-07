# Tutorial walkthrough programs

Small programs written for this repository (MIT, like the rest of Donkey) that reproduce what public
reverse-engineering tutorials teach: a crackme, a malware-triage sample, vulnerable code, stack strings
and C++ classes. `docs/TUTORIAL_WALKTHROUGHS.md` walks each tutorial step in Donkey and records the result.

They are not part of the test suite. Build them with GCC 13 on Linux x86-64:

```bash
mkdir -p build-walkthroughs && cd build-walkthroughs
for n in crackme triage vuln stackstr; do
  gcc -O0 -g -o $n ../tests/walkthroughs/src/$n.c && cp $n $n.stripped && strip $n.stripped
done
g++ -O0 -g -o shapes ../tests/walkthroughs/src/shapes.cpp && cp shapes shapes.stripped && strip shapes.stripped
for n in crackme triage vuln; do gcc -O2 -o $n.O2 ../tests/walkthroughs/src/$n.c; done
```

The results depend on the compiler's output, so they are recorded with the compiler version
(Ubuntu GCC 13.3.0, default flags: PIE, stack protector, fortify at -O2).
