#pragma once
#include <QElapsedTimer>
#include <QFile>
#include <QJsonObject>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#endif

namespace esc {
class Recursos {
    QElapsedTimer intervalo;
    double anterior=0, uso=0;
    static double cpuMs() {
#ifdef _WIN32
        FILETIME inicio,fim,kernel,usuario;
        if(!GetProcessTimes(GetCurrentProcess(),&inicio,&fim,&kernel,&usuario)) return 0;
        auto ms=[](FILETIME t){return ((quint64(t.dwHighDateTime)<<32)|t.dwLowDateTime)/10000.;};
        return ms(kernel)+ms(usuario);
#else
        return 1000.*std::clock()/CLOCKS_PER_SEC;
#endif
    }
    static qint64 memoria() {
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS p{};
        return GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p)) ? p.WorkingSetSize : -1;
#else
        QFile f("/proc/self/statm");
        if(!f.open(QFile::ReadOnly)) return -1;
        return f.readLine().split(' ').value(1).toLongLong()*sysconf(_SC_PAGESIZE);
#endif
    }
public:
    Recursos():anterior(cpuMs()) {intervalo.start();}
    void medir(QJsonObject& msg) {
        if(intervalo.elapsed()>=500) {
            double atual=cpuMs();
            uso=(atual-anterior)*100/intervalo.restart();
            anterior=atual;
        }
        msg["cpu"]=uso;
        msg["ram"]=memoria();
    }
};
}
