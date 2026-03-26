#include "pch.h"
#include "NetworkClient.h"
#include <ws2tcpip.h>

NetworkClient::NetworkClient()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    m_sock = INVALID_SOCKET;
}

NetworkClient::~NetworkClient()
{
    Close();
    WSACleanup();
}

bool NetworkClient::Connect(const CString& ip, int port)
{
    m_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (m_sock == INVALID_SOCKET)
        return false;

    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (InetPton(AF_INET, ip, &addr.sin_addr) != 1)
        return false;

    if (connect(m_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR)
        return false;

    return true;
}

bool NetworkClient::SendCommand(const CString& cmd, CString& response)
{
    if (m_sock == INVALID_SOCKET)
        return false;

    CStringA cmdA(cmd);
    int sent = send(m_sock, cmdA, cmdA.GetLength(), 0);
    if (sent == SOCKET_ERROR)
        return false;

    char buffer[4096] = { 0 };
    int len = recv(m_sock, buffer, sizeof(buffer) - 1, 0);
    if (len <= 0)
        return false;

    buffer[len] = 0;
    response = CString(buffer);
    return true;
}

void NetworkClient::Close()
{
    if (m_sock != INVALID_SOCKET)
    {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
    }
}