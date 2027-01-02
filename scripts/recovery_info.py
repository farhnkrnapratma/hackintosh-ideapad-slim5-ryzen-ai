#!/usr/bin/env python3
"""Print the URL + AssetToken of Apple's recovery image (via OpenCorePkg's macrecovery.py).

  recovery_info.py MACRECOVERY_PY BOARD_ID OS_TYPE
  recovery_info.py MACRECOVERY_PY --verify DMG CHUNKLIST
Output, one tab-separated line each:  kind  url  token   (kind = product | chunklist | dmg)
"""
import argparse
import importlib.util
import sys

mr_path = sys.argv[1]
spec = importlib.util.spec_from_file_location("macrecovery", mr_path)
mr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mr)

if sys.argv[2] == "--verify":          # recovery_info.py MR --verify DMG CHUNKLIST
    mr.verify_image(sys.argv[3], sys.argv[4])
    print("Image matches the chunklist.")
    sys.exit(0)

board, os_type = sys.argv[2:4]

args = argparse.Namespace(board_id=board, mlb=mr.MLB_ZERO, diagnostics=False,
                          os_type=os_type, verbose=False, code="")
sess = mr.get_session(args)
info = mr.get_image_info(sess, bid=board, mlb=mr.MLB_ZERO, diag=False, os_type=os_type)
print("product", info[mr.INFO_PRODUCT], "-", sep="\t")
print("chunklist", info[mr.INFO_SIGN_LINK], info[mr.INFO_SIGN_SESS], sep="\t")
print("dmg", info[mr.INFO_IMAGE_LINK], info[mr.INFO_IMAGE_SESS], sep="\t")
