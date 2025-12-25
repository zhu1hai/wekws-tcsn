// Copyright (c) 2022 Zhendong Peng (pzd17@tsinghua.org.cn)
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//   http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <signal.h>
#include <iomanip>
#include <iostream>
#include <string>

#include "portaudio.h"  // NOLINT

#include "frontend/feature_pipeline.h"
#include "frontend/wav.h"
#include "kws/keyword_spotting.h"
#include "utils/log.h"
#include "cmath"
#include "vad/vad.h"
#include "agc/agc.h"
#include "vqe/inc/config.h"
#include "vqe/inc/imcra_omlsa_ns.h"
#include "vqe/inc/mmse_ns.h"
#include "vqe/inc/webRtc_ns.h"
#include "utils/wav_writer.h"
#include <cstdio>
#include <ctime>
#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXUserAgent.h>
#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <queue>

#define MAX_INT16 32767
#define MIN_INT16 -32768

std::string asr_online(std::vector<int16_t> &audioDataBuffer)
{
    ix::WebSocket webSocket;
    ix::SocketTLSOptions tlsOptions;
    tlsOptions.caFile = "NONE";
    webSocket.setTLSOptions(tlsOptions);    

    std::string url("wss://lvpy.chailab.cn:33000/ws/vui");
    webSocket.setUrl(url);
    //std::cout << "Connecting to " << url << "..." << std::endl;

    // Setup a callback to be fired (in a background thread, watch out for race conditions !)
    // when a message or an event (open, close, error) is received
    std::string text = "";
    auto done = false;
    webSocket.setOnMessageCallback([&webSocket, &done, &text, &audioDataBuffer](const ix::WebSocketMessagePtr& msg)
        {
            if (msg->type == ix::WebSocketMessageType::Message)
            {
	      if (msg->str.find("server_ready") != std::string::npos) {
		std::vector<uint8_t> data((uint8_t*)audioDataBuffer.data(), (uint8_t*)audioDataBuffer.data()+audioDataBuffer.size()*2);
		webSocket.sendBinary(data);
		  /*while (true) {
		  if (data_q.empty()) {
		    std::this_thread::sleep_for(std::chrono::milliseconds(10));
		    continue;
		  }
		  audo &data = data_q.front()
		    if (data.size() < 1) {
		      data_q.pop()
		      break;
		    }
		    
		    }*/
		webSocket.send("{\"signal\": \"end\""
			       ", \"tscene_id\":\"asronly\""
			       ", \"hotword\":\"长虹小白 开始清扫 暂停清扫 结束清扫\""
			       ", \"clas_scale\":1.0"			       
			       "}");
	      }
	      else if (msg->str.find("final_result") != std::string::npos)  {
		auto x = msg->str.find("final_result");
		if (x != std::string::npos) {
		  text += msg->str;
		  done = true;
		}
	      }
	      else {
		//std::cout << "received message: " << msg->str << std::endl;
		//std::cout << "> " << std::flush;
	      }
            }
            else if (msg->type == ix::WebSocketMessageType::Open)
            {
	      webSocket.send("{\"signal\": \"start\"}");
	      //std::cout << "Connection established" << std::endl;
	      //std::cout << "> " << std::flush;
            }
            else if (msg->type == ix::WebSocketMessageType::Error)
            {
                // Maybe SSL is not configured properly
                std::cout << "Connection error: " << msg->errorInfo.reason << std::endl;
                std::cout << "> " << std::flush;
            }
        }
    );
    // Now that our callback is setup, we can start our background thread and receive messages
    webSocket.start();
    while (!done) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    webSocket.close();
    return text;
}
/*int main() {

  std::ifstream file("test_asr_16k.wav", std::ios::binary);
  std::vector<uint8_t> data(1024000);
  file.read((char*)data.data(), data.size());
  auto n = file.gcount();
  //std::cout << n << std::endl;
  std::vector<int16_t> data16((int16_t*)data.data(), (int16_t*)data.data()+n/2);
  //std::cout << data16.size() << std::endl;
  
  auto x = asr_online(data16);
  std::cout << x << std::endl;
}*/


int system(const char *command);
const uint32_t SAMPLE_RATE = 16000;
const double BUFFER_DURATION = 3.0;
int vad_flag = 0;
int kws_flag = 0;
int num = 0;
int num1 = 0;
int num2 = 0;
int num3 = 0;
size_t sliceLength = 160;

int g_exiting = 0;
std::shared_ptr<wenet::FeaturePipeline> g_feature_pipeline;

void SigRoutine(int dunno) {
  if (dunno == SIGINT) {
    g_exiting = 1;
  }
}

const speechNsConfig ns_cfg = {
  0,                  // bypass
  -25,                // denoise_dB
  64,                 // banks
};

// // webRtc alg
// const speechNs2Config ns2_cfg = {
//   0,
//   NS2_SUPPRESSION_HIGH,
// };

// // imcra_omlsa alg
// const speechNs3Config ns3_cfg = {
//   0,                  // bypass
//   -25,                // denoise_dB
// };

speechNsState *ns_st = NULL; 
VadInst *vadInst = NULL;

static int initSpeechState() {
  // VQE
  ns_st = speech_ns_create(SAMPLE_RATE, sliceLength, &ns_cfg);    

  // VAD
  vadInst = WebRtcVad_Create();
  int16_t vad_mode = 1;
  if (vadInst == NULL) return -1;
  int status = WebRtcVad_Init(vadInst);
  if (status != 0) {
    printf("WebRtcVad_Init fail\n");
    WebRtcVad_Free(vadInst);
    return -1;
  }
  status = WebRtcVad_set_mode(vadInst, vad_mode);
  if (status != 0) {
    printf("WebRtcVad_set_mode fail\n");
    WebRtcVad_Free(vadInst);
    return -1;
  }

  return 0;
}

static int RecordCallback(const void* input, void* output,
                          unsigned long frames_count,  // NOLINT
                          const PaStreamCallbackTimeInfo* time_info,
                          PaStreamCallbackFlags status_flags, void* user_data) {
  const auto* pcm_data = static_cast<const int16_t*>(input);
  std::vector<int16_t> v(pcm_data, pcm_data + frames_count);

  int keep_weight = 0;
  size_t totalSamples = v.size();
  size_t startIdx = 0;
  int activeNumber = 0;

  // printf("before process!!!\n");
  // for (int i = 0; i < v.size(); i++) {
  //   printf("%d, ", v[i] * 30);
  // }
  //   printf("\n");

  while (startIdx + sliceLength <= totalSamples)
  {
    std::vector<int16_t> sliceFrame(v.begin() + startIdx, v.begin() + startIdx + sliceLength);
    
    // Amplify signal    
    for (size_t i = 0; i < sliceLength; ++i) {
      sliceFrame[i] = sliceFrame[i] * 30.0;
      if (sliceFrame[i] > MAX_INT16) {
        sliceFrame[i] = MAX_INT16;
      } else if (sliceFrame[i] < MIN_INT16) {
        sliceFrame[i] = MIN_INT16;
      }
    }

    int nVadRet = WebRtcVad_Process(vadInst, 16000, sliceFrame.data(), sliceLength, keep_weight);

    if (nVadRet == -1) {
      printf("failed in WebRtcVad_Process\n");
      WebRtcVad_Free(vadInst);
      return -1;
    } else {
      // output result
      //printf("%d \t", nVadRet);
      if (nVadRet > 0) {
        activeNumber +=1;
      }
    }

    if (activeNumber > 3){
      vad_flag = 1;
    }

    // VQE process
    speech_ns_process(ns_st, sliceFrame.data(), sliceLength);   // Temporarily only support 16kHz with 10ms 

    // output data update
    for (size_t i = 0; i < sliceLength; i++) {
      v[startIdx + i] = static_cast<int16_t>(sliceFrame[i]);
    }

    startIdx += sliceLength;
  }

  // printf("after process!!!\n");
  // for (int i = 0; i < v.size(); i++) {
  //   printf("%d, ", v[i]);
  // }
  // printf("\n");

  

  //gain
  /*
  double currentRMS = 0.0;
  for (int16_t sample : v){
    double abs_sample = std::abs(static_cast<double>(sample));
    currentRMS += abs_sample*abs_sample;
  }
  currentRMS = std::sqrt(currentRMS / static_cast<double>(v.size()));
  //std::cout<<"currentRMS:"<<currentRMS<<std::endl;
  double targetRMS =500.0;
  double smoothingFactor = 0.8;
  double targetGain = targetRMS / currentRMS;
  static double previousGainFactor = 1.0;
  double gainFactor = (1.0 - smoothingFactor) * targetGain + smoothingFactor*previousGainFactor;
  previousGainFactor = gainFactor;
  */
  //std::cout<<"gainFactor:"<<gainFactor<<std::endl;
  // for (size_t i=0; i<v.size(); ++i) {
  //   v[i] = static_cast<int16_t>(v[i]*30.0);
  // }

  std::vector<int16_t>* buffer = static_cast<std::vector<int16_t>*>(user_data);
  buffer->insert(buffer->end(), v.begin(), v.end());
  size_t maxBufferSize = static_cast<size_t>(SAMPLE_RATE * BUFFER_DURATION);
  if (buffer->size() > maxBufferSize) {
    buffer->erase(buffer->begin(), buffer->begin() + (buffer->size() - maxBufferSize));
  }
    //for (int i; i<v.size(); i++){
    //  float sample = static_cast<float>
    //}  
    //for (int i=0;i<10;i++){
    //  std::cout<<"v:"<<v[i]<<std::endl;
    //}


    //extract feature
    g_feature_pipeline->AcceptWaveform(v);

  if (g_exiting) {
    LOG(INFO) << "Exiting loop.";
    g_feature_pipeline->set_input_finished();
    return paComplete;
  } else {
    return paContinue;
  }
}

int main(int argc, char* argv[]) {
  if (argc != 4) {
    LOG(FATAL) << "Usage: kws_main fbank_dim batch_size kws_model_path";
  }
  const int num_bins = std::stoi(argv[1]);  // Fbank feature dim
  const int batch_size = std::stoi(argv[2]);
  const std::string model_path = argv[3];
  /*
  const char* host = argv[4];
  const char* port = argv[5];
  char command[256];
  snprintf(command, sizeof(command), "/data/FunASR/funasr/runtime/websocket/build/bin/websocketclient %s %s output.wav 1", host, port);
  */
  wenet::FeaturePipelineConfig feature_config(num_bins, 16000);
  g_feature_pipeline = std::make_shared<wenet::FeaturePipeline>(feature_config);
  wekws::KeywordSpotting spotter(model_path);

  signal(SIGINT, SigRoutine);
  PaError err = Pa_Initialize();
  PaStreamParameters params;
  std::cout << err << " " << Pa_GetDeviceCount() << std::endl;
  
  int desiredDevice = 0;
  int ret = 0;

  params.device = desiredDevice;  //Pa_GetDefaultInputDevice();
  if (params.device == paNoDevice) {
    LOG(FATAL) << "Error: No default input device.";
  }
  params.channelCount = 1;
  params.sampleFormat = paInt16;
  params.suggestedLatency =
      Pa_GetDeviceInfo(params.device)->defaultLowInputLatency;
  params.hostApiSpecificStreamInfo = NULL;
  PaStream* stream;
  // Callback and spot pcm date each `interval` ms.
  int interval = 100;
  int frames_per_buffer = 16000 / 1000 * interval;
  std::string keyword = "小白";
  std::vector<int16_t> audioDataBuffer;

  ret = initSpeechState();
  if (ret != 0) {
    return ret;
  }

  Pa_OpenStream(&stream, &params, NULL, 16000, frames_per_buffer, paClipOff,
                RecordCallback, &audioDataBuffer);
  Pa_StartStream(stream);
  LOG(INFO) << "=== Now recording!! Please speak into the microphone. ===";

  std::cout << std::setiosflags(std::ios::fixed) << std::setprecision(2);
 
  while (Pa_IsStreamActive(stream)) {
    //Pa_Sleep(interval);
    num++;
    std::vector<std::vector<float>> feats;
    g_feature_pipeline->Read(batch_size, &feats);
    std::vector<std::vector<float>> prob;
    spotter.Forward(feats, &prob);
    for (int t = 0; t < prob.size(); t++) {
      //std::cout << "keywords prob:";
      for (int i = 0; i < prob[t].size(); i++) {
        //std::cout << " kw[" << i << "] " << prob[t][i];
	if (prob[t][i]>0.5 && num>20){
	  kws_flag = 1;
	  system("aplay -D hw:1,0 /data/wekws/runtime/onnxruntime/onnx/activate.wav");
	  num=0;
	  std::cout << prob[t][i] << std::endl;
	}
      }
      //std::cout << std::endl;
    }
    
    //for (int16_t sample:audioDataBuffer){
    //  std::cout << sample << std::endl;
    //}
    if (kws_flag){
      num1++;
      num3++;
      if (vad_flag){
	num2++;
	if (num2>10){
          // Online ASR
          auto x = asr_online(audioDataBuffer);
          auto q = x.substr(x.find("\"q\":")+5, x.find("\"a\":")-x.find("\"q\":")-7);
	  if (q.find(keyword) && num3>20){
	    std::cout<<"停止清扫"<<std::endl;
	    num3 = 0;
	  }
          std::cout<<"识别结果："<<q<<std::endl;
          // Offline ASR
          /*saveWav("output.wav", audioDataBuffer, SAMPLE_RATE);
          FILE* pipe = popen(command, "r");
          if (!pipe){
            std::cerr << "无法执行命令" << std::endl;
          }
          char result[128];
          std::string res = "";
          while(!feof(pipe)){
            if(fgets(result,128,pipe) != NULL){
              res += result;
            }
          }
          pclose(pipe);
          std::cout<<"识别结果："<<res<<std::endl;*/
	  vad_flag=0;
	  num2=0;
	}
	//else{
        //  vad_flag=0;
	//  num2=0;
	//}
      }
      else{
	if(num1>20){
	  num1 = 0;
          kws_flag=0;	
	}
      }
    }
    else{
      vad_flag = 0;
    }
    //std::cout << "num1 " << num1 << std::endl;
    //std::cout << "num2 " << num2 << std::endl;
    //std::cout << "kws_flag " << kws_flag << std::endl;
    //std::cout << "vad_flag " << vad_flag << std::endl;
  }

  speech_ns_destroy(ns_st);
  WebRtcVad_Free(vadInst);

  Pa_CloseStream(stream);
  Pa_Terminate();

  return ret;
}