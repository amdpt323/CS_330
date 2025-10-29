
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>


off_t Calculate_Size(char * path){

    DIR * dir = opendir(path); // open dir
    off_t res = 0;

    if(dir == NULL){
        printf("Unable to execute\n");
        return -1;
    }

    struct dirent * subdir;
    while((subdir = readdir(dir))){
        if(strcmp(subdir->d_name,".")==0 || strcmp(subdir->d_name,"..")==0) // skip the current recursion and path to parent directory
            continue;
        
        char fullpath[4096];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, subdir->d_name); // take in the enties path else

        struct stat subdir_stat; // use lstat as stat doesnot differenciate between symlinks rather direct move into that
        if(lstat(fullpath,&subdir_stat)==-1){
            perror("Stat Error\n");
            exit(EXIT_FAILURE);
        }

        if(S_ISREG(subdir_stat.st_mode)){
            res += subdir_stat.st_size; // if it is a regulare file add its size
        }else{
            if(S_ISLNK(subdir_stat.st_mode)){
                char tempPath[4096]; // if its a symlink move the sym link path to the fullpath buffer
                ssize_t len = readlink(fullpath,tempPath,sizeof(tempPath)-1);
                if(len==-1){
                    perror("readlink");
                    exit(EXIT_FAILURE);
                }
                tempPath[len]='\0';
                strncpy(fullpath,tempPath,sizeof(tempPath));
            }

            int fd[2]; // create pipe
            
            if(pipe(fd)==-1){
                perror("pipe\n");
                exit(EXIT_FAILURE);
            }
            
            int pid = fork();
            if(pid==-1){
                perror("fork");
                exit(EXIT_FAILURE);
            }

            if(!pid){//child process
                close(fd[0]);
                dup2(fd[1],1);
                execl("./myDU","myDU",fullpath,NULL);
                perror("execl\n");
                exit(EXIT_FAILURE);
            }else{
                // read the value form the child process 
                // check if its a valid number and it is then add it to the size
                close(fd[1]);
                wait(NULL);
                char buffer[256] = {0};
                ssize_t bufLen = read(fd[0],buffer,sizeof(buffer)-1);
                buffer[bufLen] = '\0';
                close(fd[0]);

                char * end;
                off_t childSize = strtoull(buffer,&end,10);
                if(*end != '\0'){
                    perror("strtoull\n");
                    exit(EXIT_FAILURE);
                }

                res += childSize;
            }
        }
    }

    closedir(dir);
    return res;
}

int main(int argc, char * argv[]){
    
    if(argc != 2){
        printf("Unable to Execute\n");
        return 0;
    }

    char * dir = argv[1];
    off_t ans = Calculate_Size(dir);

    printf("%ld",ans);

}