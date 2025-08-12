#include<iostream>
#include<WinSock2.h>
#include<WS2tcpip.h>
#include<thread>
#include<string>
using namespace std;

#pragma comment(lib,"ws2_32.lib")

bool Initialize()
{
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

void sendMessage(SOCKET s)
{
    cout << " Enter your chat name : " << endl;
    string name;
    getline(cin, name);
    string message;
    while (true)
    {
        getline(cin, message);
        string msg = name + " : " + message;
        int byteSent = send(s, msg.c_str(), msg.length(), 0); //sending message to server
        if (byteSent == SOCKET_ERROR)
        {
            cout << "Error Sending Messages !" << endl;
            break;
        }
        if (message == "Quit")
        {
            cout << "Stopping the Chat :)" << endl;
            break;
        }
    }
    closesocket(s);
    WSACleanup();
}
void recieveMessage(SOCKET s)
{
    char buffer[4096];
    int recvlength;
    string msg = "";
    while (true)
    {
        recvlength = recv(s, buffer, sizeof(buffer), 0); //receiving message from server
        if (recvlength <= 0)
        {
            cout << "Disconnected from Server!" << endl;
            break;
        }
        else
        {
            msg = string(buffer, recvlength);
            cout << msg << endl;
        }
    }
    closesocket(s);
    WSACleanup();
}

int main()
{
    if (!Initialize())
    {
        cout << "Initialization Failed!" << endl;
        return 1;
    }
    // Create Socket
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET)
    {
        cout << "Invalid Socket Created" << endl;
        WSACleanup();  // Always clean up Winsock resources
        return 1;
    }

    int port = 12345;
    sockaddr_in serverAddr;
    string serverAddress = "127.0.0.1"; //localhost
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, serverAddress.c_str(), &(serverAddr.sin_addr));

    if (connect(s, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Unable to connect to the server" << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }
    cout << "Successfully connected to server!" << endl;

    //need to create threads to parallely send and receive messages

    thread sender(sendMessage, s);
    thread receiver(recieveMessage, s);

    sender.join();
    receiver.join();


    // no need to cleanup as the threads will take care of it with the help of the closesocket function inside the sendMessage and recieveMessage functions
    return 0;
}
