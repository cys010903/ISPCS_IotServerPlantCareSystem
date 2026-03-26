#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>
#include <stdint.h>

#include "db_queue.h"
#include "sensor_buffer.h"
#include "event_log.h"
#include "sensor_thread.h"
#include "plant_threshold_cache.h"

extern DBQueue g_db_queue;
extern SensorBuffer g_sensor_buffer;
extern EventLog g_event_log;

#define SENSOR_PORT 9001
#define BUF_SIZE 4096

static void push_db_req(int client_sock, const char* text)
{
    DBRequest req;
    memset(&req, 0, sizeof(req));
    req.type = DB_REQ_SENSOR;
    req.client_sock = client_sock;
    snprintf(req.query, DB_QUERY_SIZE, "%s", text);
    db_queue_push(&g_db_queue, &req);
}

static void push_event_req(int client_sock, int plant_id, const char* event_type, const char* message)
{
    char event_req[256];

    event_log_push(&g_event_log, plant_id, event_type, message);

    snprintf(event_req, sizeof(event_req),
        "INSERT_EVENT %d %s %s",
        plant_id, event_type, message);

    push_db_req(client_sock, event_req);
}


static void evaluate_sensor_events(
    int client_sock,
    int plant_id,
    double temp,
    double humi,
    int soil,
    int light)
{
    PlantThreshold threshold;

    if (!plant_threshold_cache_get(plant_id, &threshold)) {
        return;
    }

    if (temp < threshold.temp_min) {
        push_event_req(client_sock, plant_id, "TEMP_LOW_ALERT", "Temperature_too_low");
    }
    else if (temp > threshold.temp_max) {
        push_event_req(client_sock, plant_id, "TEMP_HIGH_ALERT", "Temperature_too_high");
    }

    if (humi < threshold.humi_min) {
        push_event_req(client_sock, plant_id, "HUMI_LOW_ALERT", "Humidity_too_low");
    }
    else if (humi > threshold.humi_max) {
        push_event_req(client_sock, plant_id, "HUMI_HIGH_ALERT", "Humidity_too_high");
    }

    if (soil < threshold.soil_min) {
        push_event_req(client_sock, plant_id, "SOIL_LOW_ALERT", "Soil_moisture_too_low");
    }
    else if (soil > threshold.soil_max) {
        push_event_req(client_sock, plant_id, "SOIL_HIGH_ALERT", "Soil_moisture_too_high");
    }

    if (light < threshold.light_min) {
        push_event_req(client_sock, plant_id, "LIGHT_LOW_ALERT", "Light_too_low");
    }
    else if (light > threshold.light_max) {
        push_event_req(client_sock, plant_id, "LIGHT_HIGH_ALERT", "Light_too_high");
    }
}

void* sensor_thread_main(void* arg)
{
    (void)arg;

    int s, c;
    struct sockaddr_in a, ca;
    socklen_t l;
    char buf[BUF_SIZE];

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == -1) {
        perror("socket");
        return NULL;
    }

    {
        int opt = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    }

    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;
    a.sin_port = htons(SENSOR_PORT);

    if (bind(s, (struct sockaddr*)&a, sizeof(a)) == -1) {
        perror("bind");
        close(s);
        return NULL;
    }

    if (listen(s, 5) == -1) {
        perror("listen");
        close(s);
        return NULL;
    }

    printf("sensor thread listening on %d\n", SENSOR_PORT);

    while (1)
    {
        l = sizeof(ca);
        c = accept(s, (struct sockaddr*)&ca, &l);
        if (c == -1) continue;

        while (1)
        {
            int n = recv(c, buf, BUF_SIZE - 1, 0);
            int plant_id, soil, light;
            double temp, humi;
            Reading r;
            time_t now;
            struct tm tm_now;

            if (n <= 0) break;
            buf[n] = '\0';

            if (sscanf(buf, "POST_SENSOR_DATA %d %lf %lf %d %d",
                       &plant_id, &temp, &humi, &soil, &light) != 5) {
                continue;
            }

            memset(&r, 0, sizeof(r));
            r.plant_id = plant_id;
            r.ts_ms = (uint64_t)time(NULL) * 1000;
            r.temp_c = temp;
            r.humi_pct = humi;
            r.soil_raw = soil;
            r.cds_raw = light;

            now = time(NULL);
            localtime_r(&now, &tm_now);
            strftime(r.created_at, sizeof(r.created_at), "%Y-%m-%d %H:%M:%S", &tm_now);

            sensor_buffer_push(&g_sensor_buffer, &r);

            evaluate_sensor_events(c, plant_id, temp, humi, soil, light);

            push_db_req(c, buf);
        }

        close(c);
    }

    close(s);
    return NULL;
}
