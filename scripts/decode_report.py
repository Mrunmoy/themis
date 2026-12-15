#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Decode the bounded standalone qualification report, including scaling metrics."""
import struct
BASE_KEYS=['magic','checks','failures','parse_cycles','query_cycles','stack_bytes','tree_bytes','node_bytes','property_bytes','fixture_bytes','board_bytes']
SCALE_KEYS=['devices','blob_bytes','parse_status','parse_cycles','discovery_cycles','work_status','work_cycles','node_status','byte_status','repetitions','repeat_mean_cycles','repeat_failures','stack_first','stack_last']
def decode(data):
 words=struct.unpack('<'+str(len(BASE_KEYS)+3*len(SCALE_KEYS))+'I',data)
 result=dict(zip(BASE_KEYS,words[:len(BASE_KEYS)]))
 result['scaling']=[dict(zip(SCALE_KEYS,words[11+i*14:11+(i+1)*14])) for i in range(3)]
 return result
