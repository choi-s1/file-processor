//
// Created by swc2005t on 25. 10. 31..
//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>

#define FIFO_C2S "fifo_c2s"
#define FIFO_S2C "fifo_s2c"
#define BUF_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s <input_file> <mode>\n", argv[0]);
        exit(1);
    }

    char *input_file = argv[1];
    char *mode = argv[2];
    FILE *fp = fopen(input_file, "r");
    if (!fp) {
        perror("파일 열기 실패");
        exit(1);
    }

    int fd_c2s, fd_s2c;
    mkfifo(FIFO_C2S, 0666);
    mkfifo(FIFO_S2C, 0666);

    fd_c2s = open(FIFO_C2S, O_WRONLY);
    fd_s2c = open(FIFO_S2C, O_RDONLY);

    // 모드 전송
    write(fd_c2s, mode, strlen(mode) + 1);

    struct timeval start, end;
    gettimeofday(&start, NULL);

    char line[BUF_SIZE], result[BUF_SIZE];
    int line_num = 0;

    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        printf("%d번째 줄 전송...\n", line_num);
        write(fd_c2s, line, strlen(line) + 1);

        memset(result, 0, sizeof(result));
        read(fd_s2c, result, sizeof(result));
        printf("%d번째 줄 결과 수신: %s\n", line_num, result);
    }

    // END 메시지 전송
    write(fd_c2s, "END", 4);

    gettimeofday(&end, NULL);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;

    printf("\n=== 처리 통계 ===\n");
    printf("처리 모드: %s\n", mode);
    printf("처리한 줄 수: %d줄\n", line_num);
    printf("소요 시간: %.2f초\n", elapsed);

    fclose(fp);
    close(fd_c2s);
    close(fd_s2c);
    return 0;
}
