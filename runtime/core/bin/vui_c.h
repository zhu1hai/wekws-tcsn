#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __cplusplus
extern "C" {
#endif
struct CMessage {
    int type;
    const char* data;
};

struct CVui {
    void* cpp_instance;
    void (*messageCallback)(const struct CMessage*, void*);
    void *messageCallbackdata;
};


struct CVui* vui_create();
void vui_start(struct CVui* vui);
void vui_stop(struct CVui* vui);
void vui_destroy(struct CVui* vui);

void vui_setHotWords(struct CVui* vui, const char* hotWords);
void vui_setDeviceUUID(struct CVui* vui, const char* device_uuid);
void vui_setOnMessageCallback(struct CVui* vui, void (*callback)(const struct CMessage*, void*), void*);


#ifdef __cplusplus
}
#endif
/*
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
  struct CVui {};

struct CMessage {
    int type;
    char* data;
};

typedef void (*MessageCallback)(const struct CMessage*);

struct CVui* create_vui();

void set_message_callback(struct CVui* vui, MessageCallback callback);

void start_vui(struct CVui* vui);

void stop_vui(struct CVui* vui);

void destroy_vui(struct CVui* vui);

void set_hot_words(struct CVui* vui, const char* hot_words);

#ifdef __cplusplus
}
#endif
*/
