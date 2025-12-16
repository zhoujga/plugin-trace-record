#ifndef PIE_PLUGIN_H
#define PIE_PLUGIN_H

#ifdef __cplusplus
extern "C" {
#endif

void * pie_plugin_create(const char *plugin_name, const char *data_path);
void * pie_plugin_do(void *pie_plugin, const char *command, int *size);
void pie_plugin_destroy(void *pie_plugin);

#ifdef __cplusplus
}
#endif

#endif//PIE_PLUGIN_H
