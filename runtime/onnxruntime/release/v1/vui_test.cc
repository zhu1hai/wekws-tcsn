#include <iostream>
#include "vui.h"

int main(int argc, char* argv[]) {
    auto vui = Vui();
    vui.hot_words = "长虹小白 开始清扫 暂停清扫 结束清扫 返回基站";
    int a = 0;
    int b = 0;

    // Set the message callback
    vui.setOnMessageCallback([&a, &b](const Message& message) {
      std::cout << "Received message type: " << message.type << ", data: " << message.data << std::endl;
      if (message.type==1){   
        system("aplay -D hw:1,0 /data/wekws/runtime/onnxruntime/onnx/activate.wav");
	}
      if(message.data.find("开始清扫") != std::string::npos ){
        std::cout << "开始清扫"<< std::endl;
	}
      else if(message.data.find("暂停清扫") != std::string::npos){
        std::cout << "暂停清扫"<< std::endl;
      }
      else if(message.data.find("结束清扫") != std::string::npos){
        std::cout << "结束清扫"<< std::endl;
      }
      else if(message.data.find("返回基站") != std::string::npos){
        std::cout << "返回基站"<< std::endl;
      }
      else{
        
      }
    });

    vui.start();
    // Sleep for 10 seconds (for demonstration purposes)
    std::this_thread::sleep_for(std::chrono::seconds(100000000000000));

    vui.stop(); // Stop Vui

    return 0;
}
