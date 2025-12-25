import os
import sys
from pathlib import Path

if __name__ == '__main__':
    input_txt = sys.argv[1]
    output_txt = sys.argv[2]
    root_path = "/data/github_project/wekws_drsn/wekws-main/examples/hey_snips/s0/"
    in_path = Path(root_path + input_txt)
    output_path = Path(root_path + output_txt)
    thr_list = []
    far_list = []
    frr_list = []
    with in_path.open('r',encoding='utf-8') as rf:
        for line in rf:
            thr, far, frr = line.strip('\n').split(' ')
            thr_list.append(thr)
            far_list.append(far)
            frr_list.append(frr)
    thr_list, far_list, frr_list = thr_list[::-1], far_list[::-1], frr_list[::-1]
    with output_path.open('a',encoding='utf-8') as wf:
        wf.write("hey_snips\n")
        wf.write("0.0 1.0 1.00\n")
        for i in range(len(thr_list)):
            line = f"{far_list[i]} {frr_list[i]} {thr_list[i]}\n"
            wf.write(line)
        
