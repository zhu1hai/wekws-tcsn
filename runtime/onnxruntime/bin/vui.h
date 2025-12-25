#ifndef __VUI_H
#define __VUI_H
#include <functional> // For std::function
#include <thread>
#include <vector>

#define MAX_INT16 32767
#define MIN_INT16 -32768

struct Message {
    int type;
    std::string data;
};

class Vui {
public:
    using MessageCallback = std::function<void(const Message&)>;
    Vui();
    void setOnMessageCallback(const MessageCallback& callback);
    void start();
    void stop();
    void run();
    std::string hot_words;
    std::string device_uuid;
private:
    void* stream;
    MessageCallback messageCallback;
    bool _quit;
    std::thread _thread;
    int g_exiting;
    
    int desiredDevice;
    int frames_per_buffer;
    std::vector<int16_t> audioDataBuffer;
    std::string keyword1;
    std::string keyword2;
    std::string keyword3;
    std::string keyword4;
    std::string keyword5;
    std::string keyword6;
};

#endif
