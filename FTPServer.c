//Server Application
////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Header FIle Inclusion
//
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include<stdio.h>               //printf , scanf
#include<string.h>              //memset , memcmp
#include<stdlib.h>              //malloc , free

#include<unistd.h>              //close , write , read
#include<fcntl.h>               //creat , unlink

#include<sys/socket.h>          //socket, bind , listen , accept , connect , sockaddr
#include<netinet/in.h>          //sockaddr_in , htons
#include<arpa/inet.h>           //inet_pton
#include<sys/stat.h>            
#include<stdbool.h>

//////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Function Name : SendFileToClient
//  Author : Riddhi Dattatraya Sonawane
//  Date : 08/02/2026
//  Input : Client Socekt Fd , Name of file to be transferred
//  Output : Nothing
//
/////////////////////////////////////////////////////////////////////////////////////////////////////

void SendFileToClient(int ClientSocket, char * FileName)
{
    int fd = 0;
    struct stat sobj;
    char Buffer[1024] = {'\0'};
    
    char Header[64] = {'\0'};

    int BytesRead = 0;

    fd = open(FileName,O_RDONLY);

    //Unable to open file
    if(fd < 0)
    {
        //Sends Error message to client
        write(ClientSocket,"ERR\n",4);

        return;
    }

    stat(FileName,&sobj);

    //header : "Okay 1700"
    snprintf(Header,sizeof(Header),"OK %ld",(long)sobj.st_size);

    //Write header to client
    write(ClientSocket,Header,strlen(Header));

    //Send actual file contents
    while((BytesRead = read(fd,Buffer,sizeof(Buffer))) > 0)
    {
        //Send the data to client
        write(ClientSocket,Buffer,BytesRead);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Command Line Argument Application
//  1st Argument : Port Number
//  
////////////////////////////////////////////////////////////////////////////////////////////////////////

int main(int argc, char * argv[])
{
    int ServerSocket = 0;
    int ClientSocket = 0;
    int iPort = 0;
    int iRet = 0;

    char FileName[50] = {'\0'};
    
    pid_t pid = 0;

    struct sockaddr_in ServerAddr;
    struct sockaddr_in ClientAddr;

    socklen_t AddrLen = sizeof(ClientAddr);


    if((argc < 2) || (argc > 2))
    {
        printf("Unable to proceed as invalid number of arguments\n");
        printf("Please provide Port Numeber\n");
    }

    //Port Number of server
    iPort = atoi(argv[1]);


    /////////////////////////////////////////////////////////////////////////////////////////////////////
    //
    //  Step 1 : Create TCP Socket
    //
    /////////////////////////////////////////////////////////////////////////////////////////////////////

    ServerSocket = socket(AF_INET,SOCK_STREAM,0);

    if(ServerSocket == -1)
    {
        printf("Unable to create Sevrer Socket\n");
        return -1;
    }

    /////////////////////////////////////////////////////////////////////////////////////////////////////
    //
    //  Step 2 : Bind Socket to IP and Port Number
    //
    /////////////////////////////////////////////////////////////////////////////////////////////////////
    
    memset(&ServerAddr,0,sizeof(ServerAddr));

    //Intialise the structure
    ServerAddr.sin_family = AF_INET;
    ServerAddr.sin_port = htons(iPort);
    ServerAddr.sin_addr.s_addr = INADDR_ANY;

    iRet = bind(ServerSocket,(struct sockaddr *)&ServerAddr,sizeof(ServerAddr));

    if(iRet == -1)
    {
        printf("Unable to bind\n");
        close(ServerSocket);
        return -1;
    }

    /////////////////////////////////////////////////////////////////////////////////////////////////////
    //
    //  Step 3 : Listen for client connections
    //
    /////////////////////////////////////////////////////////////////////////////////////////////////////

    iRet = listen(ServerSocket,11);

    if(iRet == -1)
    {
        printf("Server unable to listen to the request\n");
        close(ServerSocket);
        return -1;
    }

    printf("Server is Live on port : %d\n",iPort);

    /////////////////////////////////////////////////////////////////////////////////////////////////////
    //
    //  Loop which accpets client requests continously
    //
    /////////////////////////////////////////////////////////////////////////////////////////////////////

    //Loop to accept multiple client request
    while(1)
    {
        /////////////////////////////////////////////////////////////////////////////////////////////////////
        //
        //  Step 4 : Accept the client request
        //
        /////////////////////////////////////////////////////////////////////////////////////////////////////

        memset(&ClientAddr,0,sizeof(ClientAddr));

        printf("Server is waiting for client request\n");

        ClientSocket = accept(ServerSocket,(struct sockaddr *)&ClientAddr,&AddrLen);
    
        if(ClientSocket < 0)
        {
            printf("Unable to accept Client request\n");

            continue;   //used for while
        }       

        printf("Client gets connected : %s\n",inet_ntoa(ClientAddr.sin_addr));

        /////////////////////////////////////////////////////////////////////////////////////////////////////
        //
        //  Step 5 : Create new process to handle client request
        //
        /////////////////////////////////////////////////////////////////////////////////////////////////////

        pid = fork();

        if(pid < 0)
        {
            printf("Unable to create a new process for client request\n");
            close(ClientSocket);

            continue;
        }

        //New Process gets created for client
        if(pid == 0)
        {
            printf("New Process created for client request\n");
            close(ServerSocket);

            iRet = read(ClientSocket,FileName,sizeof(FileName));

            printf("Requested file by Client : %s\n",FileName);

            FileName[strcspn(FileName, "\r\n")] = '\0';

            SendFileToClient(ClientSocket,FileName);

            close(ClientSocket);

            printf("File Transfer Done and Client Disconnected\n");

            exit(0);                //Kill the child Process
            //break;                  //Imp (Remove)
        }   //End of if (fork)
        else
        {
            close(ClientSocket);
        }   //End of else
    }       //End of while
    
    close(ServerSocket);
    return 0;
}