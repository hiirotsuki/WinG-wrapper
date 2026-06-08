#ifndef PLUGINLOADER_H
#define PLUGINLOADER_H

typedef struct
{
	HMODULE hModules[128];
	int count;
}
PluginList;

void LoadPluginsFromDirectory(LPCWSTR directoryPath, PluginList *plugins);

#endif
