#include <iostream>
#include "vui.h"

int main(int argc, char* argv[]) {
    auto vui = Vui();
    vui.hot_words = "开始清扫 暂停清扫 结束清扫 返回基站"; //当前轮ASR在识别到关键词后终止，进入下一轮激活
    vui.device_uuid = "CH001ML001"; // 设置设备唯一UUID编码
    int a = 0;
    int b = 0;

    // Set the message callback
    vui.setOnMessageCallback([&a, &b](const Message& message) {
      if (message.type==1){   
        std::cout << "Received message type: " << message.type << ", data: " << message.data << std::endl;
	}
    });

    vui.start();

    // Sleep for 10 seconds (for demonstration purposes)
    std::this_thread::sleep_for(std::chrono::seconds(100000000000000));

    vui.stop(); // Stop Vui

    return 0;
}
