#include "redis.h"
#include <stdio.h>

#define m1 8
#define m2 128

unsigned max_bucket_index(unsigned *buckets, int n) {
	unsigned max_val = 0, max_num = 0;

	for(int i = 0; i < n; i++) {
		if(buckets[i] > max_val) {
			max_val = buckets[i];
			max_num = i;
		}
	}
	return max_num;
}

int main() {
	char key[16];
	unsigned buckets_m1[m1] = {0};
	unsigned buckets_m2[m2] = {0};

	for(int i = 1; i <= 100; i++) {
		snprintf(key, sizeof key, "k%d", i);
		buckets_m1[hash_val(key, m1)]++;
		buckets_m2[hash_val(key, m2)]++;
	}

	unsigned max_num1 = max_bucket_index(buckets_m1, m1);
	unsigned max_num2 = max_bucket_index(buckets_m2, m2);

	printf("m=%d, 平均 %.2f, 最长 %u\n", m1, 100.0/m1, buckets_m1[max_num1]);
	printf("m=%d, 平均 %.2f, 最长 %u\n", m2, 100.0/m2, buckets_m2[max_num2]);

	return 0;
}
