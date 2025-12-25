#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXUserAgent.h>
#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <queue>
#include <codecvt>

std::string asr_online(std::vector<int16_t> &audioDataBuffer, std::string &hot_words)
{
    ix::WebSocket webSocket;
    // 配置 WebSocket 选项
    ix::SocketTLSOptions tlsOptions;
    //std::cout<<tlsOptions.verify_none<<std::endl;
    tlsOptions.caFile = "NONE";//verify_none = ix::verifyNone; // 忽略 SSL 证书验证
    webSocket.setTLSOptions(tlsOptions);    

    // Connect to a server with encryption
    // See https://machinezone.github.io/IXWebSocket/usage/#tls-support-and-configuration
    //     https://github.com/machinezone/IXWebSocket/issues/386#issuecomment-1105235227 (self signed certificates)
    std::string url("wss://lvpy.chailab.cn:33000/ws/vui");
    //std::string url("ws://10.4.208.62:30081"); // ok
    webSocket.setUrl(url);
    //std::cout << "Connecting to " << url << "..." << std::endl;

    // Setup a callback to be fired (in a background thread, watch out for race conditions !)
    // when a message or an event (open, close, error) is received
    std::string text = "";
    auto done = false;
    webSocket.setOnMessageCallback([&webSocket, &done, &text, &audioDataBuffer, &hot_words](const ix::WebSocketMessagePtr& msg)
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
		std::string s = "";
		s += "{\"signal\": \"end\"";
		s += ", \"tscene_id\":\"asronly\"";
		s += ", \"hotword\":\"";
		//s += "长虹小白 开始清扫 暂停清扫 结束清扫";
		s += hot_words;
		s += "\"";
		s += ", \"clas_scale\":1.0";
		s += "}";
		webSocket.send(s);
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
int main() {
  std::ifstream file("test_asr_16k.wav", std::ios::binary);
  if (!file.is_open()) {
        std::cout << "wget https://chiq.eu.org/doc/nfs/test_asr_16k.wav\nto get sample wav" << std::endl;
        return 1; // 返回一个错误代码或退出程序
  }
  std::vector<uint8_t> data(1024000);
  file.read((char*)data.data(), data.size());
  auto n = file.gcount();
  //std::cout << n << std::endl;
  std::vector<int16_t> data16((int16_t*)data.data(), (int16_t*)data.data()+n/2);
  //std::cout << data16.size() << std::endl;
  
  /*while (!file.eof()) {
    file.read((char*)data.data(), data.size());
    auto n = file.gcount();
    auto result = webSocket.sendBinary(data);
    file.close();*/
  std::string hot_words = "";
  auto x = asr_online(data16, hot_words);
  auto q = x.substr(x.find("\"q\":")+5, x.find("\"a\":")-x.find("\"q\":")-7);
  std::cout << x << std::endl;
  std::cout << q << std::endl;
  return 0;
}
