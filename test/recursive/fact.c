
int main();

void _start() {
	main();
	while(1);
}

int fact(int n) {
	if(n <= 2)
		return 2;
	else
		return n * fact(n - 1);
}

int main() {
	return fact(10);
}
