#include "../plugin-trace-record.h"
#include "symbol-export.h"
#include "pie-plugin.h"
#include "symbol-export.h"
#include <atomic>
#include <mutex>
#include <sqlite3.h>
#include <thread>
#include <zmq.h>
#include <fmt/format.h>
#include "nlohmann/json.hpp"

SYMBOL_EXPORT const char * plugin_trace_record_version()
{
#ifndef GIT_VERSION
#define GIT_VERSION no_git_version
#endif
#define VERSION_QUOTE(name) #name
#define VERSION_STR(macro) VERSION_QUOTE(macro)
    return VERSION_STR(GIT_VERSION);
#undef VERSION_QUOTE
#undef VERSION_STR
}

//数据库名称
static constexpr auto plugin_position_record_db_name = "/pietrace.db";
//数据表是否存在
const char *plugin_position_record_check_sql0 = "select name from sqlite_master where type='table' and name='{}'";
//创建数据表
const char *plugin_position_record_create_sql0 = "create table IF NOT EXISTS '{}'(id INTEGER PRIMARY KEY AUTOINCREMENT,\
                                                time TEXT,\
                                                text TEXT)";
//插入数据
const char *plugin_position_record_insert_sql0 = "INSERT INTO '{}' (time, text) values('{}', '{}')";

//清空数据
const char *plugin_position_record_delete_sql0  = "DELETE FROM '{}'";


static constexpr auto plugin_position_record_msgbus_ipc_pub_protocol = "ipc://piemsgbuspub.ipc";
static constexpr auto plugin_position_record_msgbus_ws_pub_protocol = "ws://127.0.0.1:11698";
static constexpr auto plugin_position_record_msgbus_tcp_pub_protocol = "tcp://127.0.0.1:21698";
static constexpr auto plugin_position_record_header_rmc_0 = "MOD_COM,$GNRMC,";
static constexpr auto plugin_position_record_header_rmc_1 = "MOD_COM,$GPRMC,";
static constexpr auto plugin_position_record_header_rmc_2 = "MOD_COM,$BDRMC,";
static constexpr auto plugin_position_record_header_rmc_3 = "MOD_NET,$GNRMC,";
static constexpr auto plugin_position_record_header_rmc_4 = "MOD_NET,$GPRMC,";
static constexpr auto plugin_position_record_header_rmc_5 = "MOD_NET,$BDRMC,";
static constexpr auto plugin_position_record_header_rmc_6 = "MOD_PIENAVI,CN.PIESAT.CROSS.NMEAPARSER,NMEA,$GNRMC,";
static constexpr auto plugin_position_record_header_rmc_7 = "MOD_PIENAVI,CN.PIESAT.CROSS.NMEAPARSER,NMEA,$GPRMC,";
static constexpr auto plugin_position_record_header_rmc_8 = "MOD_PIENAVI,CN.PIESAT.CROSS.NMEAPARSER,NMEA,$BDRMC,";
static constexpr auto plugin_position_record_header_route_start = "MOD_CMD,CN.PIESAT.CROSS.NAVIGATION,ROUTESTART,";
static constexpr auto plugin_position_record_header_guidance_start = "MOD_CMD,CN.PIESAT.CROSS.NAVIGATION,GUIDESTART,";
static constexpr auto plugin_position_record_header_guidance_stop = "MOD_CMD,CN.PIESAT.CROSS.NAVIGATION,GUIDESTOP,";
static constexpr auto plugin_position_record_header_route_start_2 = "MOD_PIENAVI,CN.PIESAT.CROSS.NAVIGATION,ROUTESTART,";
static constexpr auto plugin_position_record_header_guidance_start_2 = "MOD_PIENAVI,CN.PIESAT.CROSS.NAVIGATION,GUIDESTART,";
static constexpr auto plugin_position_record_header_guidance_stop_2 = "MOD_PIENAVI,CN.PIESAT.CROSS.NAVIGATION,GUIDESTOP,";


struct _handle_plugin_position_record {
    char *m_db_path{ nullptr};
    sqlite3 * m_db{nullptr};
    std::mutex m_mutex;
    std::thread *m_sub_thread{nullptr};
    std::atomic_bool m_sub_thread_exit{false};
    ~_handle_plugin_position_record();
};

_handle_plugin_position_record::~_handle_plugin_position_record() {
    if (m_db_path != nullptr) {
        free(m_db_path);
        m_db_path = nullptr;
    }
    if (m_db != nullptr) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
    m_sub_thread_exit.store(true);
    if (m_sub_thread != nullptr) {
        m_sub_thread->join();
        delete m_sub_thread;
    }
}

int plugin_position_record_sqlite3_open(const char* db_path, sqlite3 *&p_DB){
    if(p_DB != nullptr)
    {
        return -1;
    }
    int res = sqlite3_open_v2(db_path, &p_DB, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (SQLITE_OK != res)
    {
        if (p_DB != nullptr)
        {
            sqlite3_close(p_DB);
            p_DB = nullptr;
        }
    }
    return res;
}

_handle_plugin_position_record * plugin_position_record_create(const char* db_root_path) {
    _handle_plugin_position_record * handle = nullptr;
    if (db_root_path != nullptr) {
        //记录数据库路径
        handle = new _handle_plugin_position_record();
        //创建数据库
        auto db_path = fmt::format("{}{}", db_root_path, plugin_position_record_db_name);
        handle->m_db_path = (char*) malloc(db_path.length() + 1);
        memcpy(handle->m_db_path, db_path.c_str(), db_path.length() + 1);

        int status = plugin_position_record_sqlite3_open(handle->m_db_path, handle->m_db);
        if (status != 0) { //创建数据库失败
            delete handle;
            handle = nullptr;
        }
    }
    return handle;
}

std::string plugin_position_record_compute_system_time() {
    time_t tt;
    struct tm *t;
    tt = time(0);
    t = localtime(&tt);
    char char_time[50] = {};
    sprintf(char_time, "%04d-%02d-%02d %02d:%02d:%02d", t->tm_year + 1900,
            t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
    std::string str_system_time = static_cast<std::string>(char_time);
    return str_system_time;
}

bool plugin_position_record_sqlite3_check_table_exists(sqlite3 *p_DB, const char* table_name) {
    std::string sql = fmt::format(plugin_position_record_check_sql0, table_name);
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(p_DB, sql.c_str(), -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            return true;
        } else {
            return false;
        }
    } else {
        return false;
    }
}

std::string plugin_position_record_current_time() {
    auto now = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    std::string current_second = fmt::format("{}", duration.count());
    return current_second;
}

int plugin_position_recode_sqlite3_exec(sqlite3 *p_DB,const char* sql){
    if(p_DB == nullptr)
        return -1;
    char *p_err_msg = nullptr;
    int rec = sqlite3_exec(p_DB, sql, nullptr, nullptr, &p_err_msg);
    if (rec != SQLITE_OK) {
        //printf("error_msg:%s\n", p_err_msg);
        sqlite3_free(p_err_msg);
    }
    return rec;
}

void plugin_position_record_start(_handle_plugin_position_record *handle) {
    handle->m_sub_thread = new std::thread([handle]{
        void * context = zmq_ctx_new();
        void * socket = zmq_socket(context, ZMQ_SUB);
        int flag = 0;
        int ret = zmq_connect(socket, plugin_position_record_msgbus_tcp_pub_protocol);
        if (ret != 0) {
            flag = 1;
            ret = zmq_connect(socket, plugin_position_record_msgbus_ipc_pub_protocol);
        }
        if (ret != 0) {
            flag = 2;
            ret = zmq_connect(socket, plugin_position_record_msgbus_ws_pub_protocol);
        }
        //设置接收超时
        int time_out = 100;
        zmq_setsockopt(socket, ZMQ_RCVTIMEO, &time_out, sizeof(time_out));
        //设置订阅主题
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_0, strlen(plugin_position_record_header_rmc_0));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_1, strlen(plugin_position_record_header_rmc_1));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_2, strlen(plugin_position_record_header_rmc_2));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_3, strlen(plugin_position_record_header_rmc_3));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_4, strlen(plugin_position_record_header_rmc_4));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_5, strlen(plugin_position_record_header_rmc_5));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_6, strlen(plugin_position_record_header_rmc_6));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_7, strlen(plugin_position_record_header_rmc_7));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_rmc_8, strlen(plugin_position_record_header_rmc_8));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_route_start, strlen(plugin_position_record_header_route_start));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_guidance_start, strlen(plugin_position_record_header_guidance_start));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_guidance_stop, strlen(plugin_position_record_header_guidance_stop));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_route_start_2, strlen(plugin_position_record_header_route_start_2));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_guidance_start_2, strlen(plugin_position_record_header_guidance_start_2));
        ret = zmq_setsockopt(socket, ZMQ_SUBSCRIBE, plugin_position_record_header_guidance_stop_2, strlen(plugin_position_record_header_guidance_stop_2));
        int linger = 0;
        zmq_setsockopt(socket, ZMQ_LINGER, &linger, sizeof(linger));
        std::string full_msg_bak; //保存规划命令
        std::string table_name;
        while (!handle->m_sub_thread_exit.load()) {
            std::string full_msg;
            int size = 0;
            while (true) {
                //接收消息
                zmq_msg_t sub_msg;
                zmq_msg_init(&sub_msg);
                int msg_size = -1;
                msg_size = zmq_msg_recv(&sub_msg, socket, 0);
                if (msg_size == -1) {
                    zmq_msg_close(&sub_msg);
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    break;
                }
                std::unique_ptr<char[]> msg_char = std::unique_ptr<char[]>(new char[msg_size + 1]{0});
                memcpy(msg_char.get(), zmq_msg_data(&sub_msg), msg_size);
                full_msg += std::string(msg_char.get());
                int more;
                size_t more_size = sizeof(more);
                zmq_getsockopt(socket, ZMQ_RCVMORE, &more, &more_size);
                size += msg_size;
                zmq_msg_close(&sub_msg);
                if (!more)
                    break;
            }
            if (size > 0) {
                std::lock_guard<std::mutex> lock_guard(handle->m_mutex);
                //将消息保存到数据库
                if (strncmp(full_msg.c_str(), plugin_position_record_header_route_start, strlen(plugin_position_record_header_route_start)) == 0) {
                    //规划命令
                    full_msg_bak = full_msg;
                }
                else if (strncmp(full_msg.c_str(), plugin_position_record_header_route_start_2, strlen(plugin_position_record_header_route_start_2)) == 0) {
                    //规划命令
                    full_msg_bak = full_msg.replace(0, strlen(plugin_position_record_header_route_start_2), plugin_position_record_header_route_start);
                }
                else if (strncmp(full_msg.c_str(), plugin_position_record_header_guidance_start, strlen(plugin_position_record_header_guidance_start)) == 0) {
                    //引导命令
                    //创建数据表
                    table_name.clear();
                    std::string request_json = full_msg.substr(strlen(plugin_position_record_header_guidance_start));
                    nlohmann::json json_object = nlohmann::json::parse(request_json.c_str());
                    int guide_index = json_object["param"]["guideindex"];
                    table_name = fmt::format("{}_{}", guide_index, plugin_position_record_compute_system_time()); ///表名:规划路线index_时间戳
                    //printf("++++++++++++++++++++create table %s\n", table_name.c_str());
                    //为避免重复添加数据，需要检查数据表是否存在
                    bool table_exists = plugin_position_record_sqlite3_check_table_exists(handle->m_db, table_name.c_str());
                    //printf("table_exists:%d\n", table_exists);
                    if (!table_exists) {
                        std::string sql_create = fmt::format(plugin_position_record_create_sql0, table_name.c_str());
                        //printf("sql_create:%s\n", sql_create.c_str());
                        int rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_create.c_str());
                        //printf("create table result:%d\n", rec);
                        if (rec == 0) {//表创建成功
                            //首次插入规划命令
                            std::string sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg_bak.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                            //插入引导命令
                            sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                        }
                    }
                    else {
                        //删除该表的所有数据
                        std::string sql_delete = fmt::format(plugin_position_record_delete_sql0, table_name.c_str());
                        int rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_delete.c_str());
                        if (rec == 0) {//表数据删除成功
                            //插入规划命令
                            std::string sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg_bak.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                            //插入引导命令
                            sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                        }
                    }
                }
                else if (strncmp(full_msg.c_str(), plugin_position_record_header_guidance_start_2, strlen(plugin_position_record_header_guidance_start_2)) == 0) {
                    //引导命令
                    //创建数据表
                    table_name.clear();
                    std::string request_json = full_msg.substr(strlen(plugin_position_record_header_guidance_start_2));
                    nlohmann::json json_object = nlohmann::json::parse(request_json.c_str());
                    int guide_index = json_object["param"]["guideindex"];
                    table_name = fmt::format("{}_{}", guide_index, plugin_position_record_compute_system_time()); ///表名:规划路线index_时间戳
                    //printf("++++++++++++++++++++create table %s\n", table_name.c_str());
                    //为避免重复添加数据，需要检查数据表是否存在
                    bool table_exists = plugin_position_record_sqlite3_check_table_exists(handle->m_db, table_name.c_str());
                    //printf("table_exists:%d\n", table_exists);
                    if (!table_exists) {
                        std::string sql_create = fmt::format(plugin_position_record_create_sql0, table_name.c_str());
                        //printf("sql_create:%s\n", sql_create.c_str());
                        int rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_create.c_str());
                        //printf("create table result:%d\n", rec);
                        if (rec == 0) {//表创建成功
                            //首次插入规划命令
                            std::string sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg_bak.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                            //插入引导命令
                            full_msg.replace(0, strlen(plugin_position_record_header_guidance_start_2), plugin_position_record_header_guidance_start);
                            sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                        }
                    }
                    else {
                        //删除该表的所有数据
                        std::string sql_delete = fmt::format(plugin_position_record_delete_sql0, table_name.c_str());
                        int rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_delete.c_str());
                        if (rec == 0) {//表数据删除成功
                            //插入规划命令
                            std::string sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg_bak.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                            //插入引导命令
                            full_msg.replace(0, strlen(plugin_position_record_header_guidance_start_2), plugin_position_record_header_guidance_start);
                            sql_insert0 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg.c_str());
                            rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert0.c_str());
                        }
                    }
                }
                else if (strncmp(full_msg.c_str(), plugin_position_record_header_guidance_stop, strlen(plugin_position_record_header_guidance_stop)) == 0) {
                    //引导结束停止记录RMC
                    table_name.clear();
                }
                else {
                    if (!table_name.empty()) {
                        //插入RMC消息
                        std::string sql_insert1 = fmt::format(plugin_position_record_insert_sql0, table_name.c_str(), plugin_position_record_current_time().c_str(), full_msg.c_str());
                        int rec = plugin_position_recode_sqlite3_exec(handle->m_db, sql_insert1.c_str());
                    }
                }
            }
        }
        if (flag == 0) {
            zmq_disconnect(socket, plugin_position_record_msgbus_tcp_pub_protocol);
        } else if (flag == 1) {
            zmq_disconnect(socket, plugin_position_record_msgbus_ipc_pub_protocol);
        } else {
            zmq_disconnect(socket, plugin_position_record_msgbus_ws_pub_protocol);
        }
        zmq_close(socket);
        zmq_ctx_destroy(context);
    });

}

SYMBOL_EXPORT const char * plugin_position_record_version()
{
#ifndef GIT_VERSION
#define GIT_VERSION no_git_version
#endif
#define VERSION_QUOTE(name) #name
#define VERSION_STR(macro) VERSION_QUOTE(macro)
    return VERSION_STR(GIT_VERSION);
#undef VERSION_QUOTE
#undef VERSION_STR
}

SYMBOL_EXPORT void * pie_plugin_create(const char *plugin_name, const char *data_path) {
    auto *handle = plugin_position_record_create(data_path);
    if (handle != nullptr) {
        plugin_position_record_start(handle);
        return static_cast<void *>(handle);
    } else {
        return nullptr;
    }
}

SYMBOL_EXPORT void * pie_plugin_do(void *pie_plugin, const char *command, int *size) {
    *size = 0;
    std::string result_string = "plugin-position-record command is no result";
    char* result = nullptr;
    *size = static_cast<int>(result_string.length());
    result = (char *) malloc(result_string.length() + 1);
    memcpy(result, result_string.c_str(), result_string.length() + 1);
    return result;
}

void plugin_position_record_destroy(_handle_plugin_position_record *handle){
    if (handle == nullptr)
        return;
    delete handle;
}

SYMBOL_EXPORT void pie_plugin_destroy(void *pie_plugin) {
    plugin_position_record_destroy(static_cast<_handle_plugin_position_record *>(pie_plugin));
}
