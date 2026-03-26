#include "db.h"

int db_connect(MYSQL* conn)
{
    if (!conn) return 0;

    if (mysql_init(conn) == NULL) {
        return 0;
    }

    if (!mysql_real_connect(
            conn,
            "192.168.0.106",
            "root",
            "iot",
            "plant_db",
            0,
            NULL,
            0)) {
        return 0;
    }

    mysql_set_character_set(conn, "utf8");
    return 1;
}

void db_close(MYSQL* conn)
{
    if (!conn) return;
    mysql_close(conn);
}
