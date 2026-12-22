
fun: fun.c 
	gcc -shared -fPIC fun.c -Wl,-e,entry -o fun.so

test: test.c
	gcc test.c -ldl -o test