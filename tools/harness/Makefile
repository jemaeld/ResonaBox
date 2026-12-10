# Builds the offline harness against one module's DSP core.
#   make MODULE=trance-saw-lead && ./run synth out.wav
MODULE ?= trance-saw-lead
SRC = ../../modules/$(MODULE)/src
run: run.cpp $(SRC)/dsp.cpp $(SRC)/dsp.h $(SRC)/params.h
	g++ -std=c++17 -O2 -Wall -Wextra -fno-exceptions -Ishim -I$(SRC) run.cpp $(SRC)/dsp.cpp -o run
clean:
	rm -f run *.wav
