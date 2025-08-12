#include <iostream>
#include <WinSock2.h>                  // Windows socket library
#include <WS2tcpip.h>
#include <thread>
#include <vector>
#include <mutex>                       // For thread safety
#pragma comment(lib, "Ws2_32.lib")     // Boilerplate to use the socket library

using namespace std;

class SockF
{
public:
    bool Initialize()                  // Initialize the socket library
    {
        WSADATA data;
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }

    void InteractWithClient(SOCKET clientSocket, vector<SOCKET>& Clients, mutex& clientsMutex) // For separate threads
    {
        char buffer[4096];
        while (true)
        {
            int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0); // recv() waits for a message from the client
            if (bytesReceived <= 0) // =0 for close call from client and <0 for connection error
            {
                cout << "Client Disconnected!" << endl;
                break;
            }
            string message(buffer, bytesReceived);
            cout << "Message from Client: " << message << endl;

            // Forward message to other clients
            lock_guard<mutex> lock(clientsMutex);
            for (auto i : Clients)
            {
                if (i != clientSocket)
                {
                    send(i, message.c_str(), message.length(), 0);
                }
            }

            // Optional: Send a response back to the client
            string response = "Message Received!";
            send(clientSocket, response.c_str(), static_cast<int>(response.length()), 0);
        }

        // Remove disconnected client
        {
            lock_guard<mutex> lock(clientsMutex);
            auto it = find(Clients.begin(), Clients.end(), clientSocket);
            if (it != Clients.end())
            {
                Clients.erase(it);
            }
        }

        closesocket(clientSocket);
    }
};

int main()
{
    SockF obj;

    // Initialize Winsock
    if (!obj.Initialize())
    {
        cout << "WINSOCK Initialization Failed!" << endl;
        return 1;
    }

    // Create the socket
    SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket == INVALID_SOCKET)
    {
        cout << "Socket Creation Failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Server address setup
    int port = 12345;
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY; // Use any available network interface

    // Bind
    if (bind(listenSocket, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Binding Failed!" << endl;
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) // SOMAXCONN: Max queued connections
    {
        cout << "Listening Failed!" << endl;
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server is listening on port " << port << endl;

    vector<SOCKET> Clients;
    mutex clientsMutex; // Mutex for synchronizing access to Clients

    while (true)
    {
        // Accept a client connection
        SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);   //accept() also acts as a blocking call
        if (clientSocket == INVALID_SOCKET)
        {
            cout << "Invalid Client Socket!" << endl;
            continue; // Continue to accept other clients
        }

        {
            lock_guard<mutex> lock(clientsMutex);
            Clients.push_back(clientSocket); // Storing all the clients for forwarding messages
        }

        // Creating a thread for the connected client
        thread t1([&obj, clientSocket, &Clients, &clientsMutex]()
            { obj.InteractWithClient(clientSocket, Clients, clientsMutex); });

        t1.detach(); // Let the thread run independently
    }

    // Clean up
    closesocket(listenSocket);
    WSACleanup();

    return 0;
}

/*
    #initialize windows socket library
    #create the socket
    #get ip and port address
    #bind ip address / port with the socket
    #accep
    #recieve and send
    #end the connection
    #cleanup the winsock library
    */
