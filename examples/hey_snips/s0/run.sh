#!/bin/bash
# Copyright 2021  Binbin Zhang
#                 Menglong Xu

. ./path.sh

stage=3
stop_stage=4
num_keywords=1

config=conf/tscn.yaml
norm_mean=true
norm_var=true
gpus="4"

checkpoint= #exp/chxb_block6_stream2/10.pt
dir=exp/chxb_block6_stream

num_average=10
score_checkpoint=$dir/avg_${num_average}.pt

download_dir=/data/github_project/wekws_drsn/wekws-main/examples/hey_snips/s0/data/local # your data dir
noise_lmdb=/data/github_project/wekws_new/wekws-main/out_lmdb_noise
reverb_lmdb=/data/github_project/wekws_new/wekws-main/lmdb_reverb_train
negtive_lmdb=/data/github_project/wekws_drsn/wekws-main/examples/hey_snips/s0/data/local/out_negtive_train

. tools/parse_options.sh || exit 1;

set -euo pipefail

if [ ${stage} -le -1 ] && [ ${stop_stage} -ge -1 ]; then
  echo "Extracte all datasets"
  local/snips_data_extract.sh --dl_dir $download_dir
fi


if [ ${stage} -le 0 ] && [ ${stop_stage} -ge 0 ]; then
  echo "Preparing datasets..."
  mkdir -p dict
  echo "<filler> -1" > dict/words.txt
  echo "Hey_Snips 0" >> dict/words.txt

  for folder in dev test; do
    mkdir -p data/$folder
    json_path=$download_dir/chang_hong_xiao_bai_val_snr-5db/$folder.json
    local/prepare_data.py $download_dir/chang_hong_xiao_bai_val_snr-5db/ $json_path \
      data/$folder
  done
fi


if [ ${stage} -le 1 ] && [ ${stop_stage} -ge 1 ]; then
  #echo "Compute CMVN and Format datasets"
  #tools/compute_cmvn_stats.py --num_workers 16 --train_config $config \
  #  --in_scp data/train/wav.scp \
  #  --out_cmvn data/train/global_cmvn

  for x in dev test; do
    tools/wav_to_duration.sh --nj 4 data/$x/wav.scp data/$x/wav.dur
    tools/make_list.py data/$x/wav.scp data/$x/text \
      data/$x/wav.dur data/$x/data.list
  done
fi


if [ ${stage} -le 2 ] && [ ${stop_stage} -ge 2 ]; then
  echo "Start training ..."
  mkdir -p $dir
  cmvn_opts=
  $norm_mean && cmvn_opts="--cmvn_file data/train/global_cmvn"
  $norm_var && cmvn_opts="$cmvn_opts --norm_var"
  num_gpus=$(echo $gpus | awk -F ',' '{print NF}')
  torchrun --standalone --nnodes=1 --nproc_per_node=$num_gpus \
   wekws/bin/train.py --gpus $gpus \
    --config $config \
    --train_data data/train/data.list \
    --cv_data data/dev/data.list \
    --model_dir $dir \
    --num_workers 16 \
    --num_keywords $num_keywords \
    --min_duration 50 \
    --seed 777 \
    $cmvn_opts \
    ${reverb_lmdb:+--reverb_lmdb $reverb_lmdb} \
    ${noise_lmdb:+--noise_lmdb $noise_lmdb} \
    ${negtive_lmdb:+--negtive_lmdb $negtive_lmdb} \
    ${checkpoint:+--checkpoint $checkpoint}
fi

if [ ${stage} -le 3 ] && [ ${stop_stage} -ge 3 ]; then
  echo "Do model average, Compute FRR/FAR ..."
  python wekws/bin/average_model.py \
    --dst_model $score_checkpoint \
    --src_path $dir  \
    --num ${num_average} \
    --val_best
  result_dir=$dir/test_$(basename $score_checkpoint)
  mkdir -p $result_dir
  python  wekws/bin/score.py \
    --config $dir/config.yaml \
    --test_data data/test/data.list \
    --reverb_lmdb $reverb_lmdb \
    --noise_lmdb $noise_lmdb \
    --gpu $gpus\
    --batch_size 128 \
    --checkpoint $score_checkpoint \
    --score_file $result_dir/score.txt \
    --num_workers 16
  first_keyword=0
  last_keyword=$(($num_keywords+$first_keyword-1))
  for keyword in $(seq $first_keyword $last_keyword); do
    python wekws/bin/compute_det.py \
      --keyword $keyword \
      --test_data data/test/data.list \
      --score_file $result_dir/score.txt \
      --stats_file $result_dir/stats.${keyword}.txt
  done
  python wekws/bin/plot_det_curve.py \
	  --keywords_dict dict/words.txt \
    --stats_dir $result_dir \
    --figure_file $result_dir/det.png \
    --xlim 10 \
    --x_step 2 \
    --ylim 100 \
    --y_step 5
fi


if [ ${stage} -le 4 ] && [ ${stop_stage} -ge 4 ]; then
  jit_model=$(basename $score_checkpoint | sed -e 's:.pt$:.zip:g')
  onnx_model=$(basename $score_checkpoint | sed -e 's:.pt$:.onnx:g')
#  python wekws/bin/static_quantize.py \
#    --config $dir/config.yaml \
#    --test_data data/test/data.list.small \
#    --checkpoint $score_checkpoint \
#    --num_workers 5 \
#    --script_model $dir/$jit_model \
#    --onnx_model $dir/$onnx_model
  python wekws/bin/export_jit.py \
    --config $dir/config.yaml \
    --checkpoint $score_checkpoint \
    --jit_model $dir/$jit_model
  python wekws/bin/export_onnx.py \
    --config $dir/config.yaml \
    --checkpoint $score_checkpoint \
    --onnx_model $dir/$onnx_model
fi
