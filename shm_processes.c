#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

int main() {
    int shmid;
    int *ShmPTR;
    pid_t pid;

    // Request shared memory space for TWO integers 
    // ShmPTR[0] will be the BankAccount
    // ShmPTR[1] will be the Turn
    shmid = shmget(IPC_PRIVATE, 2 * sizeof(int), IPC_CREAT | 0666);
    if (shmid < 0) {
        printf("*** shmget error (server) ***\n");
        exit(1);
    }

    // Attach the shared memory to the process's address space
    ShmPTR = (int *) shmat(shmid, NULL, 0);
    if ((long) ShmPTR == -1) {
        printf("*** shmat error (server) ***\n");
        exit(1);
    }

    // Initialize both to 0
    ShmPTR[0] = 0; // BankAccount
    ShmPTR[1] = 0; // Turn

    // Seed the random number generator so we get different results each run
    srand(time(NULL));

    pid = fork();
    if (pid < 0) {
        printf("*** fork error (server) ***\n");
        exit(1);
    }

    // ----------------------------------------
    // Parent Process (Dear Old Dad)
    // ----------------------------------------
    if (pid > 0) {
        for (int i = 0; i < 25; i++) {
            // 1. Sleep random amount of time (0 - 5 seconds)
            sleep(rand() % 6);

            // 2. Strict Alternation: Loop while Turn != 0 (Busy wait)
            while (ShmPTR[1] != 0);

            // CRITICAL SECTION STARTS HERE
            // 3. Copy BankAccount to local variable
            int account = ShmPTR[0];

            // 4. Check if account is <= 100
            if (account <= 100) {
                // Random balance to give (0 to 100)
                int balance = rand() % 101; 
                
                if (balance % 2 == 0) {
                    // Even number: Deposit
                    account += balance;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
                } else {
                    // Odd number: No money
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
            } else {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
            }

            // 5. Copy local account back to Shared Memory BankAccount
            ShmPTR[0] = account;
            
            // 6. Set Turn to 1 (Hand over the lock to the Child)
            ShmPTR[1] = 1;
        }

        // Wait for child to finish to prevent zombies
        wait(NULL);

        // Detach and clean up shared memory
        shmdt((void *) ShmPTR);
        shmctl(shmid, IPC_RMID, NULL);
    }
    
    // ----------------------------------------
    // Child Process (Poor Student)
    // ----------------------------------------
    else {
        for (int i = 0; i < 25; i++) {
            // 1. Sleep random amount of time (0 - 5 seconds)
            sleep(rand() % 6);

            // 2. Strict Alternation: Loop while Turn != 1 (Busy wait)
            while (ShmPTR[1] != 1);

            // CRITICAL SECTION STARTS HERE
            // 3. Copy BankAccount to local variable
            int account = ShmPTR[0];

            // 4. Generate amount student needs (0 to 50)
            int balance = rand() % 51;
            printf("Poor Student needs $%d\n", balance);

            if (balance <= account) {
                // Enough cash to withdraw
                account -= balance;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
            } else {
                // Not enough cash
                printf("Poor Student: Not Enough Cash ($%d)\n", account);
            }

            // 5. Copy local account back to Shared Memory BankAccount
            ShmPTR[0] = account;
            
            // 6. Set Turn to 0 (Hand over the lock to the Parent)
            ShmPTR[1] = 0;
        }
        
        exit(0);
    }

    return 0;
}