# TCSN: Temporal Convolution Shrinkage Network for Keyword Spotting
### Hai Zhu, Xin Wang, Kun Wang, Huayi Zhan
> This is the source code (based on WeKWS([github](https://github.com/wenet-e2e/wekws))) for ICASSP 2024 paper: **"Temporal Convolution Shrinkage Network for Keyword Spotting"**

Paper:[https://ieeexplore.ieee.org/document/10446268]

## Abstract
In this paper, we introduce a novel temporal convolutional shrinkage network to enhance feature learning from noisy speech signals. Taking into account the non-stationary nature of speech signals, we introduce an approach that integrates time-varying soft thresholding with a temporal convolutional network. This enhancement aims to improve the robustness of the KWS model against noise.

Our experiments demonstrate the effectiveness of the proposed model in noise suppression, resulting in an improved performance of the KWS system in noisy environments. Furthermore, an ablation study provides verification of the efficacy of the proposed shrinkage layer and the soft thresholding processing.

<figure>
    <img src="./images/figure1.png" alt="The diagram illustrates the overall architecture of the KWS model, with TCN as the basic backbone, encompassing 4 blocks." style="display: block; margin: 0 auto; max-width: 80%;">
    <figcaption style="text-align: center; font-style: italic; margin-top: 0.5em;">
        <strong>Figure 1</strong>: Overall architecture of the KWS model with TCN as the basic backbone, encompassing 4 blocks.
    </figcaption>
</figure>

<figure>
    <img src="./images/figure2.png" alt="The structure of our proposed TCSN." style="display: block; margin: 0 auto; max-width: 80%;">
    <figcaption style="text-align: center; font-style: italic; margin-top: 0.5em;">
        <strong>Figure 2</strong>: Structure of the proposed Temporal Convolution Shrinkage Network (TCSN).
    </figcaption>
</figure>

## Experiments

<figure>
    <img src="./images/figure3.png" alt="The influence of different hyper-parameters" style="display: block; margin: 0 auto; max-width: 80%;">
    <figcaption style="text-align: center; font-style: italic; margin-top: 0.5em;">
        <strong>Figure 3</strong>: The influence of different hyper-parameters.
    </figcaption>
</figure>

<figure>
    <img src="./images/table1.png" alt="FRR(%) comparison of TCN and TCSN with FAH fixed at 0.5/1.0." style="display: block; margin: 0 auto; max-width: 80%;">
    <figcaption style="text-align: center; font-style: italic; margin-top: 0.5em;">
        <strong>Table 1</strong>: FRR(%) comparison of TCN and TCSN with FAH fixed at 0.5/1.0.
    </figcaption>
</figure>

<figure>
    <img src="./images/table2.png" alt="A comparison of the number of parameters, multi- plications per second, and FRR (%) (with FAH=0.5 or 1.0) between TCSN and other models." style="display: block; margin: 0 auto; max-width: 80%;">
    <figcaption style="text-align: center; font-style: italic; margin-top: 0.5em;">
        <strong>Table 2</strong>: A comparison of the number of parameters, multiplications per second, and FRR (%) (with FAH=0.5 or 1.0) between TCSN and other models.
    </figcaption>
</figure>

<figure>
    <img src="./images/figure4.png" alt="The enhancement results on TCN and TCSN" style="display: block; margin: 0 auto; max-width: 80%;">
    <figcaption style="text-align: center; font-style: italic; margin-top: 0.5em;">
        <strong>Figure 4</strong>: The enhancement results on TCN and TCSN.
    </figcaption>
</figure>

### Install

- Clone the repo
``` sh
git clone https://gitee.com/haizhu19/kws-tcsn.git
```

- Install Conda: please see https://docs.conda.io/en/latest/miniconda.html
- Create Conda env:

``` sh
conda create -n wekws python=3.8
conda activate wekws
pip install -r requirements.txt
conda install pytorch=1.10.0 torchaudio=0.10.0 cudatoolkit=11.1 -c pytorch -c conda-forge
```

## Dataset

* [Hey Snips](https://github.com/sonos/keyword-spotting-research-datasets)
* [Google Speech Command](https://arxiv.org/pdf/1804.03209.pdf)
* [Hi Miya(你好米雅)](http://www.aishelltech.com/wakeup_data)
* [Hi Xiaowen(你好小问)](http://openslr.org/87/)

## onnxruntime

* how to build:
``` sh
cd runtime/onnxruntime/
mkdir build
cmake ..
cmake --build .
```

* how to run
``` sh
./build/bin/stream_kws_main fbank_dim batch_size kws_model_path asr_host asr_port
 for example: ./build/bin/stream_kws_main 40 2 onnx/tcsn_block2_changhongxiaobai.onnx 127.0.0.1 8889
```

## Reference

* WeKWS
  ([github](https://github.com/wenet-e2e/wekws)
  [Paper](https://arxiv.org/pdf/2210.16743.pdf))
