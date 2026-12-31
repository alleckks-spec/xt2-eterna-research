# X-T2 card preflight checks

The [small Python module](../../tools/xt2_media_guard.py) contains three pure
checks for a host-side workflow. It performs no device I/O. Run the synthetic
tests from the repository root with `python3 -B tools/test_xt2_media_guard.py`.

* Compare the complete normalized volume tuple on return. Require distinct
  nonempty identifiers before treating two volumes as separate. Cloned
  identifiers cannot establish physical identity.
* Record JPEG paths case-insensitively and compare both the candidate path
  and a content digest against the earlier inventory. A rename or an exact
  copy alone cannot qualify. Camera identity and file validity still require
  separate checks.
* A shorter test read can pass while a longer read exceeds its time budget.
  In a local model, the shorter read took about 2.26 seconds with one injected
  delay and about 3.06 seconds with a larger delay. In the latter case the
  fragmented larger file missed its deadline. This experimental host policy
  accepts positive integer readings up to 2.30 seconds. It deliberately
  rejects some working media. It cannot predict latency spikes.

These checks have synthetic coverage only. No installation or hardware
recovery result follows from them.
