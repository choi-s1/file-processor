//
// Created by swc2005t on 25. 10. 31..
//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>

#define FIFO_C2S "fifo_c2s"
#define FIFO_S2C "fifo_s2c"
#define BUF_SIZE 1024

// 문자열 뒤집기 함수
void reverse_str(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char tmp = str[i];
        str[i] = str[len - i - 1];
        str[len - i - 1] = tmp;
    }
}

// 단어 수 세기 함수
int count_words(const char *str) {
    int count = 0, in_word = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] != ' ' && str[i] != '\n' && !in_word) {
            in_word = 1;
            count++;
        } else if (str[i] == ' ' || str[i] == '\n') {
            in_word = 0;
        }
    }
    return count;
}

int main() {
    int fd_c2s, fd_s2c;
    char buf[BUF_SIZE];
    char mode[16];
    int line = 0;

    // FIFO 생성 (없을 시)
    mkfifo(FIFO_C2S, 0666);
    mkfifo(FIFO_S2C, 0666);

    printf("서버 시작\n");

    // 클라이언트가 FIFO 열 때까지 대기
    fd_c2s = open(FIFO_C2S, O_RDONLY);
    fd_s2c = open(FIFO_S2C, O_WRONLY);

    // 첫 번째 메시지로 mode를 받음
    read(fd_c2s, mode, sizeof(mode));
    printf("처리 모드: %s\n", mode);

    // 데이터 수신 루프
    while (1) {
        memset(buf, 0, sizeof(buf));
        int n = read(fd_c2s, buf, sizeof(buf));
        if (n <= 0) continue;

        if (strcmp(buf, "END") == 0) {
            printf("클라이언트 종료 요청 받음. 서버 종료.\n");
            break;
        }

        line++;
        printf("%d번째 줄 처리 중...\n", line);

        // 처리 모드별 동작
        char result[BUF_SIZE];
        if (strcmp(mode, "count") == 0) {
            int chars = strlen(buf) - 1; // '\n' 제외
            int words = count_words(buf);
            snprintf(result, sizeof(result), "Line %d: %d chars, %d words", line, chars, words);
        } else if (strcmp(mode, "upper") == 0) {
            for (int i = 0; buf[i]; i++)
                buf[i] = toupper(buf[i]);
            snprintf(result, sizeof(result), "%s", buf);
        } else if (strcmp(mode, "lower") == 0) {
            for (int i = 0; buf[i]; i++)
                buf[i] = tolower(buf[i]);
            snprintf(result, sizeof(result), "%s", buf);
        } else if (strcmp(mode, "reverse") == 0) {
            reverse_str(buf);
            snprintf(result, sizeof(result), "%s", buf);
        } else {
            snprintf(result, sizeof(result), "Unknown mode: %s", mode);
        }

        // 결과 전송
        write(fd_s2c, result, strlen(result) + 1);
    }

    close(fd_c2s);
    close(fd_s2c);
    unlink(FIFO_C2S);
    unlink(FIFO_S2C);

    return 0;
}
