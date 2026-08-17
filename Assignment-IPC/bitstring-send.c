#include <stdio.h>     // for printf
#include <unistd.h>    // for any linux utilities
#include <signal.h>    // for signal
#include <sys/wait.h>  // for wait() and fork
#include <string.h>    // for memset
#include <stdlib.h>    // for exit
#include <sys/types.h> // for kill
#include <stdbool.h>   // for bool

#define LENGTH 8 // The fixed length bitstring

// the buffer for the child to store the received string into
char recvdString[9];

// synchronization mechanism for notifying the parent that the child is ready to receive
bool canSend = false;
int recvdIndex = 0;

void sigHandle1(int sig)
{
    // TODO : Implement this function for when child receives a 1
    recvdString[recvdIndex++] = '1';
    kill(getppid(), SIGUSR1);
}

void sigHandle0(int sig)
{
    // TODO : Implement this function for when child receives a 0
    recvdString[recvdIndex++] = '0';
    kill(getppid(), SIGUSR1);
}

void synchronizeParent(int sig)
{ // helper function to ensure the parent only sends once the child is ready to receive
    canSend = true;
}

int main()
{
    // to ensure parent is able to understand when child is telling it that its ready to receive
    signal(SIGUSR1, synchronizeParent);
    // fork
    int cpid = fork();

    // child process
    if (cpid == 0)
    {
        /*
        TODO: Implement signal handling mechanisms to catch 1 or 0 from parent
        */
        signal(SIGUSR1, sigHandle1);
        signal(SIGUSR2, sigHandle0);
        // Sends signal to parent that child is ready to receive
        kill(getppid(), SIGUSR1);
        /*
        TODO: Add some sort of logic for what you want to do after signal is received
        */

        // Wait until all bits received 
        while(recvdIndex != LENGTH) {};

        // Null terminates the string so that it prints in an expected manner
        recvdString[8] = '\0'; 

        // Do not edit, prints the received bitstring
        printf("[Child] Received bitstring is\t%s\n", recvdString); 

        exit(0);
    }

    // parent process
    else
    {

        printf("Please input a %d-bit bitstring:\t", LENGTH);

        // buffer to store bitstring
        char tmp[256];           
        
        // Take input from user
        fgets(tmp, LENGTH + 1, stdin); 

        if (strlen(tmp) != 8)
        {
            printf("Error : Input string not of length %d\n", LENGTH);
            kill(cpid, 9);
            wait(NULL);
            exit(1);
        }

        for (int i = 0; i < LENGTH; i++)
        {
            if (!(tmp[i] == '1' || tmp[i] == '0'))
            {
                printf("Error : Input string not a bitstring at index %d char %c\n", i, tmp[i]);
                kill(cpid, 9);
                wait(NULL);
                exit(1);
            }
        }

        printf("[Parent] Input bitstring is \t%s\n", tmp);

        while (!canSend)
        {
            ;
        } // Wait until the child is ready to receive
        for (int i = 0; i < LENGTH; i++)
        {
            while(!canSend){};
            if (tmp[i] == '1')
            {
                // TODO : Add mechanism to send 1 to child
                // SIGUSR1 for 1
                kill(cpid, SIGUSR1);
            }
            else
            {
                // TODO : Add mechanism to send 0 to child
                // SIGUSR2 for 0
                kill(cpid, SIGUSR2);
            }

            canSend = false;
            //sleep(1); // This is necessary to ensure the signals 1]all get sent to child and 2] are sent in correct ordering, increase time to increase reliability
        }
        wait(NULL); // reap the child
    }
}