# Copyright (c) Alibaba, Inc. and its affiliates.

import os, sys
import matplotlib.pyplot as plt
from pathlib import Path
from matplotlib.font_manager import FontProperties
#my_font = FontProperties(fname = Path("TNR.ttf"))

def load_one_roc_txt(fid):
    lines = fid.readlines()
    fa = list()
    wk = list()
    thr = list()
    for i in range(len(lines)):
        if i%2==0:
            continue
        l = lines[i]
        tmps = l.strip().split(" ")
        if len(tmps) < 3:
            continue
        fa.append(float(tmps[0]))
        wk.append(float(tmps[1])*100)
        thr.append(float(tmps[2]))
    return fa, wk, thr


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f'Usage: {sys.argv[0]} roc_file [other_roc_file_to_compare]')
        sys.exit(-1)
    plt.figure(dpi=500)

    if len(sys.argv) == 2:
        fid1 = open(sys.argv[1])
        fa1, wk1, thr1 = load_one_roc_txt(fid1)
        plt.plot(fa1, wk1, 'r^', label='baseline')
    plt.xlim([0, 4])
    plt.ylim([0, 20])
    plt.xticks(range(0, 4+1, 1),fontsize=14)
    plt.yticks(range(0, 20+2, 2),fontsize=14)
    plt.xlabel('False Alarm Per Hour',fontsize=14)
    plt.ylabel('False Rejects Rate/%',fontsize=14)
    print('len(sys.argv):',len(sys.argv))

    if len(sys.argv) == 3:
        fid1 = open(sys.argv[1])
        fa1, wk1, thr1 = load_one_roc_txt(fid1)
        plt.plot(fa1, wk1, 'gd', label='16(64,64)-unid')
        fid2 = open(sys.argv[2])
        fa2, wk2, thr2 = load_one_roc_txt(fid2)
        plt.plot(fa2, wk2, 'bs', label='16(64,64)-bid')

    if len(sys.argv) == 5:
        fid1 = open(sys.argv[1])
        fa1, wk1, thr1 = load_one_roc_txt(fid1)
        plt.plot(fa1, wk1, 'cv', markersize=4, label='8(64,64)-bid')
        fid2 = open(sys.argv[2])
        fa2, wk2, thr2 = load_one_roc_txt(fid2)
        plt.plot(fa2, wk2, 'bs', markersize=4, label='16(64,64)-bid')
        fid3 = open(sys.argv[3])
        fa3, wk3, thr3 = load_one_roc_txt(fid3)
        plt.plot(fa3, wk3, 'gd', markersize=4, label='32(64,64)-bid')
        fid4 = open(sys.argv[4])
        fa4, wk4, thr4 = load_one_roc_txt(fid4)
        plt.plot(fa4, wk4, 'yo', markersize=4, label='64(64,64)-bid')

    if len(sys.argv) == 6:
        fid1 = open(sys.argv[1])
        fa1, wk1, thr1 = load_one_roc_txt(fid1)
        plt.plot(fa1, wk1, 'r^', markersize=4, label='TCN')
        fid2 = open(sys.argv[2])
        fa2, wk2, thr2 = load_one_roc_txt(fid2)
        plt.plot(fa2, wk2, 'bs', markersize=4, label='TCSN(δt=400 ms)')
        fid3 = open(sys.argv[3])
        fa3, wk3, thr3 = load_one_roc_txt(fid3)
        plt.plot(fa3, wk3, 'gd', markersize=4, label='TCSN(δt=100 ms)')
        fid4 = open(sys.argv[4])
        fa4, wk4, thr4 = load_one_roc_txt(fid4)
        plt.plot(fa4, wk4, 'yo', markersize=4, label='TCSN(δt=50 ms)')
        fid5 = open(sys.argv[5])
        fa5, wk5, thr5 = load_one_roc_txt(fid5)
        plt.plot(fa5, wk5, 'cv', markersize=4, label='TCSN(δt=25 ms)') 

    if len(sys.argv) == 60:
        #fid1 = open(sys.argv[1])
        #fa1, wk1, thr1 = load_one_roc_txt(fid1)
        #plt.plot(fa1, wk1, 'r^', markersize=4, label='baseline')
        fid2 = open(sys.argv[1])
        fa2, wk2, thr2 = load_one_roc_txt(fid2)
        plt.plot(fa2, wk2, 'kx', markersize=4, label='16(8,8)-bid')
        fid3 = open(sys.argv[2])
        fa3, wk3, thr3 = load_one_roc_txt(fid3)
        plt.plot(fa3, wk3, 'gd', markersize=4, label='16(16,16)-bid')
        fid4 = open(sys.argv[3])
        fa4, wk4, thr4 = load_one_roc_txt(fid4)
        plt.plot(fa4, wk4, 'yo', markersize=4, label='16(32,32)-bid')
        fid5 = open(sys.argv[4])
        fa5, wk5, thr5 = load_one_roc_txt(fid5)
        plt.plot(fa5, wk5, 'cv', markersize=4, label='16(64,64)-bid')
        fid6 = open(sys.argv[5])
        fa6, wk6, thr6 = load_one_roc_txt(fid6)
        plt.plot(fa6, wk6, 'ko', markersize=4, label='16(128,128)-bid')

    if len(sys.argv) == 9:
        fid1 = open(sys.argv[1])
        fa1, wk1, thr1 = load_one_roc_txt(fid1)
        plt.plot(fa1, wk1, 'r^', markersize=4, label='baseline')
        fid2 = open(sys.argv[2])
        fa2, wk2, thr2 = load_one_roc_txt(fid2)
        plt.plot(fa2, wk2, 'bs', markersize=4, label='tcsn_bt_l1_m8_p16')
        fid3 = open(sys.argv[3])
        fa3, wk3, thr3 = load_one_roc_txt(fid3)
        plt.plot(fa3, wk3, 'gd', markersize=4, label='tcsn_bt_l1_m16_p16')
        fid4 = open(sys.argv[4])
        fa4, wk4, thr4 = load_one_roc_txt(fid4)
        plt.plot(fa4, wk4, 'cv', markersize=4, label='tcsn_bt_l1_m32_p16')
        fid5 = open(sys.argv[5])
        fa5, wk5, thr5 = load_one_roc_txt(fid5)
        plt.plot(fa5, wk5, 'kx', markersize=4, label='tcsn_bt_l1_m64_p16')
        fid6 = open(sys.argv[6])
        fa6, wk6, thr6 = load_one_roc_txt(fid6)
        plt.plot(fa6, wk6, 'yo', markersize=4, label='tcsn_bt_l1_m128_p16')
        fid7 = open(sys.argv[7])
        fa7, wk7, thr7 = load_one_roc_txt(fid7)
        plt.plot(fa7, wk7, 'yx', markersize=4, label='TCSN_bt_l5_p16')
        fid8 = open(sys.argv[8])
        fa8, wk8, thr8 = load_one_roc_txt(fid8)
        plt.plot(fa8, wk8, 'ko', markersize=4, label='TCSN_bt_l6_p16')


    plt.legend(fontsize=14)    
    plt.grid(True, linestyle="--", alpha=0.5) 
    roc_file = sys.argv[1]
    basename = os.path.basename(roc_file)
    dirname = os.path.dirname(roc_file)
    name, ext = os.path.splitext(basename)
    out_fullname = os.path.join(dirname, f'{name}.png')
    print(out_fullname)
    plt.savefig(out_fullname)
