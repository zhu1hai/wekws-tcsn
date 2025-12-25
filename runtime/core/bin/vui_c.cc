#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vui.h"
#include "vui_c.h"
#ifdef __cplusplus
extern "C" {
#endif

  struct CVui* vui_create() {
    struct CVui* vui = (struct CVui*)malloc(sizeof(struct CVui));
    if (vui) {
      vui->cpp_instance = (void*)new Vui();
      vui->messageCallback = NULL;
      vui->messageCallbackdata = NULL;
    }
    return vui;
  }
  void vui_setOnMessageCallback(struct CVui* vui, void (*callback)(const struct CMessage*, void *), void *data) {
    if (vui && vui->cpp_instance) {
      vui->messageCallback = callback;
      vui->messageCallbackdata = data;
      auto &v = *(Vui*)vui->cpp_instance;
      v.setOnMessageCallback([vui](const Message& message) {
        struct CMessage msg;
        msg.type = message.type;
	msg.data = message.data.c_str();
	if (vui->messageCallback) {
	  vui->messageCallback(&msg, vui->messageCallbackdata);
	}
      });
    }
  }

  void vui_start(struct CVui* vui) {
    if (vui) {
      auto &v = *(Vui*)vui->cpp_instance;
      v.start();
    }
  }

  void vui_stop(struct CVui* vui) {
    if (vui) {
      auto &v = *(Vui*)vui->cpp_instance;
      v.stop();
    }
  }

  void vui_setHotWords(struct CVui* vui, const char* hotWords) {
    if (vui) {
      auto &v = *(Vui*)vui->cpp_instance;
      v.hot_words = hotWords;
    }
  }

  void vui_setDeviceUUID(struct CVui* vui, const char* device_uuid) {
    if (vui) {
      auto &v = *(Vui*)vui->cpp_instance;
      v.device_uuid = device_uuid;
    }
  }
  void vui_destroy(struct CVui* vui) {
    if (vui) {
      delete (Vui*)(vui->cpp_instance);
      vui->cpp_instance = NULL;
      free (vui);
      vui = NULL;
    }
  }
#ifdef __cplusplus
}
#endif

/*#include "vui.h"
  #include "vui_c.h"
  #ifdef __cplusplus
  extern "C" {
  #endif

  struct CVui* create_vui() {
  return (struct CVui*)new Vui();
  }

  /*void set_message_callback(struct CVui* vui, MessageCallback callback) {
  Vui* v = static_cast<Vui*>(vui);
  v->setOnMessageCallback(callback);
  }*/

/*void start_vui(struct CVui* vui) {
  Vui* v = static_cast<Vui*>(vui);
  v->start();
  }

  void stop_vui(struct CVui* vui) {
  Vui* v = static_cast<Vui*>(vui);
  v->stop();
  }

  void destroy_vui(struct CVui* vui) {
  delete static_cast<Vui*>(vui);
  }

  void set_hot_words(struct CVui* vui, const char* hot_words) {
  Vui* v = static_cast<Vui*>(vui);
  v->hot_words = hot_words;
  }

  void receive_message(struct CVui* vui, int type, const char* data) {
  if (vui && data) {
  struct CMessage message;
  message.type = type;
  message.data = strdup(data);
  Vui* v = static_cast<Vui*>(vui);
  if (v->messageCallback) {
  v->messageCallback(message);
  }
  free(message.data);
  }
  }

  #ifdef __cplusplus
  }
  #endif
*/
