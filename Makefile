all:
	$(CXX) -shared -fPIC --no-gnu-unique main.cpp -o hyprtoplr.so -g `pkg-config --cflags pixman-1 libdrm hyprland pangocairo libinput libudev wayland-server xkbcommon lua` -std=c++2b -O2
clean:
	rm ./hyprtoplr.so
