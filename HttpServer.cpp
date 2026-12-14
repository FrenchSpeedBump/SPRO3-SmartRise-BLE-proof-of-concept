#include "HttpServer.hpp"
#include "pico/cyw43_arch.h"
#include <stdio.h>
#include <string.h>

static char requestBuffer[1024] = {0};
static size_t requestLength = 0;

bool HttpServer::start(uint16_t port) // starts our http server
{
    if (listener != nullptr)
    {
        return true; // if server already on do not init it again
    }
    cyw43_arch_lwip_begin();     // allows access to lwip
    tcp_pcb *server = tcp_new(); // protocol control block - lwip uses it to store info about tcp connection or listening endpoints
    if (server == nullptr)
    {
        cyw43_arch_lwip_end();
        printf("HTTP server init failed - TCP server failed.\n");
        return false;
    }
    if (tcp_bind(server, IP_ADDR_ANY, port) != ERR_OK) // asssign ip and port to protocol control block
    {
        tcp_close(server);
        cyw43_arch_lwip_end();
        printf("HTTP server failed - TCP server binding failed.\n");
        return false;
    }
    listener = tcp_listen(server); // convert protocol control block to listening
    if (listener == nullptr)
    {
        tcp_close(server);
        cyw43_arch_lwip_end();
        printf("HTTP server failed - TCP listener failed.\n");
        return false;
    }
    tcp_arg(listener, this);
    tcp_accept(listener, onAccept); // register callback funtion(if listener accepts a connection we cann onAccept)
    cyw43_arch_lwip_end();          // closes thread safe access to lwip
    printf("HTTP server started on port: %u\n", port);
    return true;
}

err_t HttpServer::onAccept(void *arg, tcp_pcb *client, err_t err)
{
    if (err != ERR_OK || client == nullptr)
    {
        return ERR_VAL;
    }
    tcp_arg(client, arg);
    tcp_recv(client, onReceive); // register callback function when we get data
    return ERR_OK;
}

err_t HttpServer::onReceive(void *arg, tcp_pcb *client, pbuf *data, err_t err)
{
    if (data == nullptr)
    {
        requestLength = 0;
        tcp_close(client);
        return ERR_OK;
    }

    if (data->tot_len >= sizeof(requestBuffer) - requestLength)
    {
        requestLength = 0;
        pbuf_free(data);
        tcp_abort(client);
        return ERR_ABRT;
    }

    pbuf_copy_partial(
        data,
        requestBuffer + requestLength,
        data->tot_len,
        0);

    requestLength += data->tot_len;
    requestBuffer[requestLength] = '\0';

    tcp_recved(client, data->tot_len);
    pbuf_free(data);

    char *body = strstr(requestBuffer, "\r\n\r\n");

    if (body == nullptr)
    {
        return ERR_OK;
    }

    body += 4;
    char *contentLengthHeader = strstr(requestBuffer, "Content-Length:");

    if (contentLengthHeader == nullptr || contentLengthHeader >= body)
    {
        return ERR_OK;
    }

    int contentLength = 0;

    if ((sscanf(contentLengthHeader, "Content-Length: %d", &contentLength) != 1) || contentLength <= 0)
    {
        return ERR_OK;
    }
    size_t bodyLength = requestLength - (body - requestBuffer);

    if (bodyLength < static_cast<size_t>(contentLength))
    {
        return ERR_OK;
    }

    int major, minor;

    if (sscanf(body, "%d,%d", &major, &minor) == 2)
    {
        if (major >= 0 && major <= 65535 && minor >= 0 && minor <= 65535)
        {
            printf("Received major: %d\n", major);
            printf("Received minor: %d\n", minor);
            HttpServer *server = static_cast<HttpServer *>(arg);
            if (server != nullptr)
            {
                server->pendingConfig = {static_cast<uint16_t>(major), static_cast<uint16_t>(minor)};
                server->configPending = true;
            }
        }
    }

    const char *response =
        "HTTP/1.1 200 OK\r\n"
        "Access-Control-Allow-Origin: http://localhost:5173\r\n"
        "Content-Length: 2\r\n"
        "Connection: close\r\n"
        "\r\n"
        "OK";

    tcp_write(client, response, strlen(response), TCP_WRITE_FLAG_COPY);
    tcp_output(client);
    tcp_close(client);

    requestLength = 0;

    return ERR_OK;
}

void HttpServer::stop()
{
    cyw43_arch_lwip_begin();
    if (listener != nullptr)
    {
        tcp_accept(listener, nullptr);
        err_t result = tcp_close(listener);
        if (result == ERR_OK)
        {
            listener = nullptr;
            printf("HTTP server stopped\n.");
        }
        else
        {
            printf("HTTP server stop failed: %d\n", result);
        }
    }

    cyw43_arch_lwip_end();
}

bool HttpServer::getPendingConfig(BeaconConfig &config)
{
    cyw43_arch_lwip_begin();

    if (!configPending)
    {
        cyw43_arch_lwip_end();
        return false;
    }

    config = pendingConfig;
    configPending = false;

    cyw43_arch_lwip_end();

    return true;
}