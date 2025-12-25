#include "vui_c.h"

void receive_message(const struct CMessage* msg, void* data) {
  printf("%s\n", (char*)data);
  printf("Received message type: %d , data: %s\n", msg->type, msg->data);
}
int main() {
    //char *hot_words = "开始清扫 长虹小白 暂停清扫 结束清扫 返回基站 结束清扫 保存调试音频"; // 可以存储音频到本地wavs
    char *hot_words = "开始清扫 暂停清扫 结束清扫 返回基站 结束清扫";
    char *device_uuid = "CH001ML001"; // 设置设备唯一UUID编码
    struct CVui* vui = vui_create();
    vui_setHotWords(vui, hot_words);
    vui_setDeviceUUID(vui, device_uuid);
    char *data = "这里可以是任意指针，可用于在回调函数中访问外部数据/指针对象等";
    vui_setOnMessageCallback(vui, receive_message, (void*)data);

    vui_start(vui);

    system("sleep 1h");

    vui_stop(vui);
    vui_destroy(vui);

    return 0;
}
