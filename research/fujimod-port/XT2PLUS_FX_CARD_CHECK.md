# X-T2 4.41 experimental card integrity check

The [read-only checker](../../tools/check_xt2_card_set.py) recognizes three specific sets of card files from the local 2026-12-31 integration experiment. No firmware, recipes, bootloader or SD images are included. Other builds, including unmodified upstream releases and the November checkpoint, will be rejected.

Run with Python 3 on a mounted card or a copy of its root. Choose the intended mode explicitly.

```sh
python3 tools/check_xt2_card_set.py trial /path/to/card
python3 tools/check_xt2_card_set.py everyday /path/to/card
python3 tools/check_xt2_card_set.py daily /path/to/card
```

Trial uses the variant with limited write protection. Everyday identifies the regular manual-start set. Daily requires that identical regular application plus its matching automatic-start marker. A successful check only identifies the files. It cannot tell whether a camera can start them, whether flash has been modified or whether a backup can be restored. Do not use it to authorize an installation.

The script compares the application and system file to pinned SHA-256 digests, checks the exact manifest, validates marker consistency, and rejects known service files, update files and ambiguous names. Other unrelated files such as pictures are outside the check. It never writes to the card.

## Evidence and limits

Three positive reconstructions and 28 negative cases passed in temporary directories. The negative cases covered all six mode swaps, ten one-byte changes across the three sets, nine service or update file cases and three symbolic links. The helper also completed a simulated workflow with a virtual camera. This tests UI transitions and file handling only.

The local combination of [Xt2+](https://github.com/henrikx/fujifilm-x-t2-cfw/tree/helper-v0.6-beta) and [FX v35](https://github.com/wyjyyayy/xt2-fx-secondary-menu/tree/3fa9036f8bc0f2cad6e99bcf77f22d33eece4ce5) retains the stock cache service. It omits SD logging, start warnings and the extra FORMAT prompt. Both applications passed isolated ARM stage tests in six segment orders each with cache services intercepted. Nine generated menu regions matched the FX reference across five surfaces. This says nothing about display rendering or image quality.

No physical tests of the combination have been completed. Outstanding checks include cold boot, autofocus, JPEG capture and playback, EXIF, storage integrity, idle and wake. Automatic start changes internal flash and there is no verified rollback for this setup. See the [upstream warning](https://github.com/henrikx/fujifilm-x-t2-cfw/blob/helper-v0.6-beta/docs/sd-start.md). The November camera report applies only to its original files.
