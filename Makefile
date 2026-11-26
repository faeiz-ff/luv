run: 
	RUST_BACKTRACE=1 RUSTFLAGS=-Awarnings cargo run
	gcc -o main ./artifacts/main.c
	./main
