all:
	gcc fifo.c -o fifo

clean:
	rm fifo output.txt operations.txt
