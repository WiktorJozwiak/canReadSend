#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pty.h>
#include <string.h>
#include <sys/wait.h>
#include <signal.h>

int main() 
{
    int master_fd;
    pid_t pid;
    char buf[1024];

    // Open a pseudo-terminal
    pid = forkpty(&master_fd, NULL, NULL, NULL);
    if (pid == 0) {
        // Child: run canopend
        execlp("canopend", "canopend", "can0", "-i", "1", "-c", "stdio", NULL);
        perror("execlp failed");
        return 1;
    }

    // Parent: wait a bit for canopend to initialize
    sleep(1);
    while (1)
    {
        // Send SDO read command
        write(master_fd, "10 read 0x2050 0\n", strlen("10 read 0x2050 0\n"));

        sleep(2);
        // Read output
        ssize_t n = read(master_fd, buf, sizeof(buf)-1);
        if (n > 0) {
            buf[n] = '\0';
            printf("Output: %s\n", buf);
        }

        char cmd[256];

        // Extract temperature after [0]
        char *pos = strstr(buf, "[0]");
        short temp = 0;
        if (pos) 
        {
            pos += 3; // skip [0]
            while (*pos == ' ' || *pos == '\t') pos++;

            unsigned int val;
            if (sscanf(pos, "%x", &val) == 1) 
            {   // parse as hex
                temp = (int16_t)val;              // cast to signed 16-bit
                printf("Parsed temp: %d\n", temp);
            } 
            else 
            {
                printf("Failed to parse temperature\n");
            }
        }    
        else 
        {
            fprintf(stderr, "Marker [0] not found\n");
        }

        snprintf(cmd, sizeof(cmd), "mosquitto_pub -h 192.168.7.1 -t \"sensors/temperature\" -m \"%hd\"", temp);

        system(cmd);
    }
    kill(pid, SIGTERM);
    waitpid(pid, NULL, 0);
    return 0;
}
