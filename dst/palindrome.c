#include <stdio.h>
int main() {
	int n;
	scanf("%d", &n);
	int t=n;
	int s=0;
	while(n!=0){
		s*=10;
		s+=(n%10);
		n/=10;
	}
	if (s==t) {
		printf("Y\n");
	} else {
		printf("N\n");
	}
	return 0;
}
