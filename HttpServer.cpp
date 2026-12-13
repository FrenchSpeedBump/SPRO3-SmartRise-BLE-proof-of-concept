#include "HttpServer.hpp"
#include "pico/cyw43_arch.h"
#include <stdio.h>
#include <string.h>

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

err_t HttpServer::onReceive(void *arg, tcp_pcb *client, pbuf *data, err_t err) // pbuff = packet buffer(major,minor)
{
    if (data == nullptr)
    {
        tcp_close(client);
        return ERR_OK;
    }
    char buffer[128] = {0};        // receive http request
    size_t length = data->tot_len; // get lewngth of data
    if (length >= sizeof(buffer))
    {
        length = sizeof(buffer) - 1;
    }
    pbuf_copy_partial(data, buffer, length, 0); // copy from lwip pbuff to char
    tcp_recved(client, data->tot_len);
    pbuf_free(data); // relese reff to pbuf

    int major, minor;
    char *body = strstr(buffer, "\r\n\r\n");

    if (body != nullptr)
    {
        body += 4;
        if (sscanf(body, "%d,%d", &major, &minor) == 2)
        {
            if ((major >= 0 && major <= UINT16_MAX) && (minor >= 0 && minor <= UINT16_MAX))
            {
                printf("Received major: %d\n", major);
                printf("Received minor: %d\n", minor);

                HttpServer *server = static_cast<HttpServer *>(arg);

                if (server != nullptr)
                {
                    server->pendingConfig = {static_cast<uint16_t>(major),static_cast<uint16_t>(minor)};
                    server->configPending = true;
                }
            }
        }
    }

    const char *response = "HTTP/1.1 200 OK\r\n"
                           "Content-Length: 2\r\n"
                           "Connection: close\r\n"
                           "\r\n"
                           "OK"; // http response

    tcp_write(client, response, strlen(response), TCP_WRITE_FLAG_COPY); // que resoibse
    tcp_output(client);                                                 // transmit queued data
    tcp_close(client);                                                  // close gracefully connection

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

bool HttpServer::getPendingConfig(BeaconConfig& config)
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