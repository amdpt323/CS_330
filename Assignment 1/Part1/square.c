#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include <string.h>
#include <math.h>
// #include <sys/wait.h>

int main(int argc, char * arg[]){

   if(argc < 2){
    // atleast we need one argument to run;
    printf("Unable to Execute\n");
    return 0;
   }

   if(!atoi(arg[argc-1])){
    // the passed last argument is not of type number hence we terminate the program
    printf("Unable to Execute\n");
    return 0;
   }

   int input = atoi(arg[argc-1]);
   int output = input * input;

   if(argc==2){
    // we were given only one input hence printing the output
    printf("%d\n",output);
    return 0;
   }

   char str[32];
   itoa(output,str,10);
   char * nextFunc = arg[1];
   arg[argc-1]=str;
   // we are passing execv to nextFunction path with the arguments+1 which does like move the pointer of arg to the next 
   execv(nextFunc,arg+1);
   
   // execv would ideally wipe off our program above here if it run successfully but if we are retuning here means
   // something went wrong hence

   printf("Unable to Execute\n");
}