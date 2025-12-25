#!/usr/bin/env python3

# Copyright 2018-2020  Yiming Wang
#           2018-2020  Daniel Povey
#           2021       Binbin Zhang
#                      Menglong Xu
# Apache 2.0
""" This script prepares the snips data into kaldi format.
"""

import argparse
import os
import json

def findAllFilesWithSpecifiedSuffix(target_dir, target_suffix="txt"):
    find_res = []
    target_suffix_dot = "." + target_suffix
    walk_generator = os.walk(target_dir)
    for root_path, dirs, files in walk_generator:
        if len(files) < 1:
            continue
        for file in files:
            file_name, suffix_name = os.path.splitext(file)
            if suffix_name == target_suffix_dot:
                find_res.append(os.path.join(root_path, file_name))
    return find_res

def main():
    parser = argparse.ArgumentParser(description="""Prepare data.""")
    parser.add_argument('wav_dir',
                        type=str,
                        help='dir containing all the wav files')
    parser.add_argument('path', type=str, help='path to the json file')
    parser.add_argument('out_dir', type=str, help='out dir')
    args = parser.parse_args()

    utt_id_label_map = {}
    with open(args.path, 'r', encoding='utf-8') as f:
        data = json.load(f)
        utt_id, label = [], []
        for entry in data:
            if entry['duration'] > 0:
                utt_id.append(entry['id'])
                keyword_id = 0 if entry['is_hotword'] == 1 else -1
                label.append(keyword_id)
    print("len(utt_id):",len(utt_id))
    for i in range(len(utt_id)):
        utt_id_label_map[utt_id[i]] = label[i]
    file_dirs = findAllFilesWithSpecifiedSuffix(args.wav_dir,'wav')
    print("len(file_dirs):",len(file_dirs))
    abs_dir = os.path.abspath(args.wav_dir)
    #for utt, l in zip(utt_id, label):
    wav_path = os.path.join(args.out_dir, 'wav.scp')
    text_path = os.path.join(args.out_dir, 'text')
    with open(wav_path, 'w', encoding='utf-8') as f_wav, \
         open(text_path, 'w', encoding='utf-8') as f_text:
        for i in range(len(file_dirs)):
            utt = file_dirs[i].split("/")[-1]
            dataset = file_dirs[i].split("/")[-2]
            if utt in utt_id_label_map.keys():
                l = utt_id_label_map[utt]
                f_wav.write('{} {}\n'.format(utt, os.path.join(abs_dir, dataset + '/' + utt + ".wav")))
                f_text.write('{} {}\n'.format(utt, l))
            else:
                continue


if __name__ == "__main__":
    main()
