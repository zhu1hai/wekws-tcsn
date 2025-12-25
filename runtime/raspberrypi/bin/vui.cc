#include <functional> // For std::function
#include <signal.h>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <string>
#include "portaudio.h"  // NOLINT
#include "frontend/feature_pipeline.h"
#include "frontend/wav.h"
#include "kws/keyword_spotting.h"
#include "dns/denoise.h"
#include "utils/log.h"
#include "cmath"
#include "vad/vad.h"
//#include "agc/agc.h"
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
#include "vui.h"

const uint32_t SAMPLE_RATE = 16000;
const double BUFFER_DURATION = 3.0;
int num_bins = 40;
int interval = 30;
int batch_size=10;
int vad_flag = 0;
int kws_flag = 0;
int num = 0;
int num1 = 0;
int num2 = 0;
int num3 = 0;
int g_exiting = 0;
std::string model_path = "tcsn_block2.onnx";
//std::string model_path1 = "denoiser_model_b10.onnx";
std::shared_ptr<wenet::FeaturePipeline> g_feature_pipeline;
wenet::FeaturePipelineConfig feature_config(num_bins, 16000);
wekws::KeywordSpotting spotter(model_path);
//wekws::Denoise denoiser(model_path1);
PaStreamParameters params;
VadInst *vadInst = NULL;

static int initSpeechState() {
  vadInst = WebRtcVad_Create();
  int16_t vad_mode = 3;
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

//Define callback
static int RecordCallback(const void* input, void* output,
                          unsigned long frames_count,  // NOLINT
                          const PaStreamCallbackTimeInfo* time_info,
                          PaStreamCallbackFlags status_flags, void* user_data) {
  const auto* pcm_data = static_cast<const int16_t*>(input);
  std::vector<int16_t> v(pcm_data, pcm_data + frames_count);

  //std::vector<float> float_frames;
  //for (size_t i=0; i<v.size(); ++i){
   // float value = static_cast<float>(v[i])*100/32767.0f;
   // float_frames.push_back(value);
  //}
  //std::vector<int16_t> denoise_frames;
  //denoiser.Forward(v,&denoise_frames);
  //std::cout<<"denoise_frames:"<<denoise_frames.size()<<std::endl;
  //std::cout<<"v:"<<v.size()<<std::endl;
  for (size_t i=0; i<v.size(); ++i){
    //v[i] = denoise_frames[i];
    v[i] = v[i]*50;
  }
  //vad
  //VadInst *vadInst = WebRtcVad_Create();
  //int16_t vad_mode = 3;
  //if (vadInst == NULL) return -1;
  //int status = WebRtcVad_Init(vadInst);
  //if (status != 0)
  //{
  //  printf("WebRtcVad_Init fail\n");
  //  WebRtcVad_Free(vadInst);
  //  return -1;
  //}
  //status = WebRtcVad_set_mode(vadInst, vad_mode);
  //if (status != 0)
  //{
  //  printf("WebRtcVad_set_mode fail\n");
  //  WebRtcVad_Free(vadInst);
  //  return -1;
  //}

  int keep_weight = 0;
  size_t sliceLength = 160;
  size_t totalSamples = v.size();
  size_t startIdx = 0;
  int activeNumber = 0;
  while (startIdx + sliceLength <= totalSamples)
  {
    std::vector<int16_t> sliceFrame(v.begin() + startIdx, v.begin() + startIdx + sliceLength);
    int nVadRet = WebRtcVad_Process(vadInst, 16000, sliceFrame.data(), sliceLength, keep_weight);
    if (nVadRet == -1)
    {
      printf("failed in WebRtcVad_Process\n");
      WebRtcVad_Free(vadInst);
      return -1;
    }
    else
    {
      if (nVadRet > 0){
        activeNumber +=1;
      }
    }
    startIdx += sliceLength;
    if (activeNumber>10){
      vad_flag = 1;
    }
  }
  
  std::vector<int16_t>* buffer = static_cast<std::vector<int16_t>*>(user_data);
  buffer->insert(buffer->end(), v.begin(), v.end());
  size_t maxBufferSize = static_cast<size_t>(SAMPLE_RATE * BUFFER_DURATION);
  if (buffer->size() > maxBufferSize){
    buffer->erase(buffer->begin(), buffer->begin() + (buffer->size() - maxBufferSize));
  }
    g_feature_pipeline->AcceptWaveform(v);

  if (g_exiting) {
    LOG(INFO) << "Exiting loop.";
    g_feature_pipeline->set_input_finished();
    return paComplete;
  } else {
    return paContinue;
  }
}

//Define asr_online
std::string asr_online(std::vector<int16_t> &audioDataBuffer, std::string &hot_words, std::string &device_uuid)
{
  auto t0 = std::chrono::high_resolution_clock::now();
  if (hot_words.find("保存调试音频") != std::string::npos) {
    std::time_t now = std::time(nullptr);
    
    std::tm timeinfo;
    localtime_r(&now, &timeinfo); // 使用 localtime_r 来避免线程安全问题
    
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%Y%m%d%H%M%S", &timeinfo);
    
    std::string datetime(buffer);
    std::string filename = "wavs/" + datetime + ".wav";    
    saveWav(filename.c_str(), audioDataBuffer, SAMPLE_RATE);
  }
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
    webSocket.setOnMessageCallback([&webSocket, &done, &text, &audioDataBuffer, &hot_words, &device_uuid, &t0](const ix::WebSocketMessagePtr& msg){
      if (msg->type == ix::WebSocketMessageType::Message){
        if (msg->str.find("server_ready") != std::string::npos) {
	  std::cout << "ASR:(connected) " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - t0).count() << " ms" << std::endl;
          std::vector<uint8_t> data((uint8_t*)audioDataBuffer.data(), (uint8_t*)audioDataBuffer.data()+audioDataBuffer.size()*2);
          webSocket.sendBinary(data);
	  std::string s = "";
	  s += "{\"signal\": \"end\"";
	  s += ", \"tscene_id\":\"asronly\"";
	  s += ", \"openid\":\"";
	  s += device_uuid;
	  s += "\"";
	  s += ", \"hotword\":\"";
	  //s += "长虹小白 开始清扫 暂停清扫 结束清扫 返回基站 结束清扫";
	  s += hot_words;
	  s += "\"";
	  s += ", \"clas_scale\":1.0";
	  s += "}";
	  webSocket.send(s);		
	  std::cout << "ASR:(data sent) " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - t0).count() << " ms" << std::endl;
        }
        else if (msg->str.find("final_result") != std::string::npos)  {
	  std::cout << "ASR:(result got) " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - t0).count() << " ms" << std::endl;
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


Vui::Vui():_quit(false), hot_words("长虹小白 开始清扫 暂停清扫 结束清扫 返回基站"), device_uuid("sweepbot") {
  PaError err = Pa_Initialize(); 
  if (err != paNoError){
    std::cout << err << " " << Pa_GetDeviceCount() << std::endl;
  }

  desiredDevice = 0;
  int numDevices = Pa_GetDeviceCount();
  for (int i = 0; i < numDevices; ++i) {
    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(i);
    if (deviceInfo != nullptr && std::string(deviceInfo->name).find("ReSpeaker") != std::string::npos) {
      std::cout << "Found ReSpeaker device at index " << i << ": " << deviceInfo->name << std::endl;
      desiredDevice = i;
      break;
    }
  }
  
  
  params.device = desiredDevice;  //Pa_GetDefaultInputDevice();
  if (params.device == paNoDevice) {
    LOG(FATAL) << "Error: No default input device.";
  }
  params.channelCount = 1;
  params.sampleFormat = paInt16;
  params.suggestedLatency = Pa_GetDeviceInfo(params.device)->defaultLowInputLatency;
  params.hostApiSpecificStreamInfo = NULL;
      
  g_feature_pipeline = std::make_shared<wenet::FeaturePipeline>(feature_config);
  frames_per_buffer = 16000 / 1000 * interval * batch_size;
  int ret = 0;
  ret = initSpeechState();
  if (ret != 0) {
    LOG(FATAL) << "Error: vad init error!!!";
  }
}
    // Set the message callback
void Vui::setOnMessageCallback(const MessageCallback& callback) {
  messageCallback = callback;
}

void Vui::start() {
  // TODO: Implement the start() method
  // This method should start the Vui functionality
  if (_thread.joinable()) return; // We've already been started
    Pa_OpenStream((PaStream**)&stream, &params, NULL, 16000, frames_per_buffer, paClipOff,
                RecordCallback, &audioDataBuffer);
    Pa_StartStream((PaStream*)stream);
    LOG(INFO) << "=== Now recording!! Please speak into the microphone. ===";
    _thread = std::thread(&Vui::run, this);      
}

void Vui::stop() {
  _quit = true;
  g_exiting = 1;
  // TODO: Implement the stop() method
  // This method should stop the Vui functionality
  if (_thread.joinable()) {
    _thread.join(); // Wait for the thread to finish
  }
  WebRtcVad_Free(vadInst);
  Pa_CloseStream((PaStream*)stream);
  Pa_Terminate();
}

    // The run method represents the main functionality of Vui

bool containSubstring(const std::string& str, const std::vector<std::string>& substrings){
  for (const auto& substring : substrings){
    if (str.find(substring) != std::string::npos){
      return true;
    }
  }
  return false;
}

void Vui::run() {
  //while (Pa_IsStreamActive(stream)) {
  while (not _quit){
    Message message;
    message.type = 0;
    //num++;
    std::vector<std::vector<float>> feats;
    g_feature_pipeline->Read(batch_size, &feats);
    std::vector<std::vector<float>> prob;
    spotter.Forward(feats, &prob);
    for (int t = 0; t < prob.size(); t++) {
      for (int i = 0; i < prob[t].size(); i++) {
	if (prob[t][i]>0.1){
	  std::cout << prob[t][i] << std::endl;
          //saveWav("output.wav", audioDataBuffer, SAMPLE_RATE);
          kws_flag = 1;
          num=0;
	  message.type = 1;
	  message.data = "长虹小白";
        }
      }
      //std::cout << std::endl;
    }
    if (kws_flag){
      num1++;
      if (vad_flag){
        num2++;
	//std::cout<<num2<<std::endl;
        if (num2>10){
          // Online ASR
          auto x = asr_online(audioDataBuffer, hot_words, device_uuid);
          auto q = x.substr(x.find("\"q\":")+5, x.find("\"a\":")-x.find("\"q\":")-7);
	  std::string str1 = hot_words;
	  std::string str2 = q.substr(1, q.length()-2);
	  std::vector<std::string> tokens;
	  std::istringstream iss(str1);
          std::string token;
	  while (iss >> token){
	    tokens.push_back(token);
	  }
	  bool result = containSubstring(str2, tokens);
                  
	  message.type = 2;
	  message.data = q;
	  if (result){
            num1 = 0;
            kws_flag = 0;
	  }
	    vad_flag=0;
	    num2=0;
        }
      }
      if(num1>100){ //batch_size*30*num1
	num1 = 0;
	kws_flag = 0;
      }
    }
            // Call the message callback
    if (messageCallback && message.type!=0) {
      messageCallback(message);
    }
  }
}

