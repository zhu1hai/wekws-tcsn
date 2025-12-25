import pyaudio
import threading
import numpy as np
import threading
import queue
import soundfile as sf
import torchaudio.compliance.kaldi as kaldi
import torch
import time
import onnxruntime as ort

def list_devices():
    p = pyaudio.PyAudio()
    device_count = p.get_device_count()

    print("Input devices:")
    for i in range(device_count):
        device_info = p.get_device_info_by_index(i)
        print(f"{i}:{device_info['name']}")

def save_wav(audio_buffer):
    audio_data = np.concatenate(list(audio_buffer.queue))
    filename = "output.wav"
    sf.write(filename, audio_data, samplerate=16000)
    print("save wav to:",filename)

def record(device_index, audio_buffer):
    p = pyaudio.PyAudio()
    sample_rate = 16000
    channels = 1
    format = pyaudio.paInt16
    interval = 100
    chunk_size = int(16000 / 1000 * interval);
    stream = p.open(format = format,
            channels = channels,
            rate = sample_rate,
            input = True,
            frames_per_buffer = chunk_size,
            input_device_index = device_index)
    print(f"Recording from{device_index}...Ctrl+C to stop.")

    try:
        while True:
            audio_data = stream.read(chunk_size)
            audio_array = np.frombuffer(audio_data, dtype = np.int16)
            audio_buffer.put(audio_array)
            #if audio_buffer.qsize() == 60:
            #    save_wav(audio_buffer)

    except KeyboardInterrupt:
        print("Recording stoped.")
    stream.stop_stream()
    stream.close()
    p.terminate()

def compute_fbank(audio_buffer, feat_buffer):
    while True:
        audio_array = audio_buffer.get()
        audio_tensor = torch.tensor(audio_array,dtype=torch.float).unsqueeze(0)
        fbank = kaldi.fbank(audio_tensor,
            num_mel_bins=40,
            frame_length=25,
            frame_shift=10,
            dither=1.0,
            energy_floor=0.0,
            sample_frequency=16000)
        feat_buffer.put(fbank.unsqueeze(0).numpy())

def print_queue(audio_buffer, feat_buffer):
    while True:
        print(f"audio_buffer:{audio_buffer.qsize()}, feat_buffer:{feat_buffer.qsize()}")
        time.sleep(1)

def onnx_model(ort_session, cache, h_cache, feat_buffer):
    while True:
        feat = feat_buffer.get()
        onnx_output = ort_session.run(None, {
            'input': feat,
            'cache': cache,
            'h_cache': h_cache
        })
        prediction = onnx_output[0].squeeze()
        cache = onnx_output[1]
        h_cache = onnx_output[2]
        for x in prediction:
            if x>0.5:
                print("prediction:",x)


if  __name__ == "__main__":

    list_devices()
    device_index = 7
    audio_buffer = queue.Queue()
    feat_buffer = queue.Queue()
    record_thread = threading.Thread(target=record, args=(device_index, audio_buffer))
    record_thread.start()

    feat_thread = threading.Thread(target=compute_fbank, args=(audio_buffer, feat_buffer))
    feat_thread.start()
    
    #print_queue_thread = threading.Thread(target=print_queue, args=(audio_buffer, feat_buffer))
    #print_queue_thread.start()
    
    onnx_model_path = "/data/robot_speech_new/robot_speech/tcsn_onnx_models/tcsn_block2.onnx"
    ort_session = ort.InferenceSession(onnx_model_path)

    cache = torch.zeros(1,
                    64,
                    18, #(kernel_size-1)*dilation
                    dtype=torch.float).numpy()
    h_cache = torch.zeros(1,
                    16, #projection_size
                    (64-1)*2, #(memory_size-1)*block
                    dtype=torch.float).numpy()

    onnx_thread = threading.Thread(target=onnx_model, args=(ort_session, cache, h_cache, feat_buffer))
    onnx_thread.start()

    record_thread.join()
    

