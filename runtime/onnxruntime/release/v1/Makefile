all:
	sudo cp ../../bin/vui_test.cc .; sudo cp ../../bin/vui.h .; sudo /home/zhuhai/RK356x/rk356x/buildroot/output/rockchip_rk3566/host/usr/bin/aarch64-buildroot-linux-gnu-g++ vui_test.cc -L. -lvui -lixwebsocket -lpthread -lssl -lz -lcrypto -lportaudio -lonnxruntime -o vui_test
	cp ../../bin/vui_test_c.c .; cp ../../bin/vui_c.h .;/home/wk/robot_speech/buildroot/output/rockchip_rk3566/host/bin/aarch64-buildroot-linux-gnu-gcc vui_test_c.c -L. -lvui -lixwebsocket -lpthread -lssl -lz -lcrypto -lportaudio -lonnxruntime -o vui_test_c
