#pragma once
#include "protocol.hpp"
#include <sstream>
#include <cstdlib>
#include <climits>
#include <sys/stat.h>

namespace bf {
struct Option {
    string name,value,scope;
    int64_t lo=0,hi=0;
    vector<string> values;
    bool editable=false;
    string step(const string& old,int delta) const {
        if(!editable) return value;
        if(!values.empty()) {
            int idx=std::find(values.begin(),values.end(),old)-values.begin();
            return values[std::clamp(idx+delta,0,int(values.size())-1)];
        }
        return to_string(std::clamp(int64_t(std::stoll(old))+delta,lo,hi));
    }
};
inline bool token(const string& s) {
    return !s.empty() && s.size()<=64 &&
        s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789.-")==string::npos;
}
inline vector<Option> parseOptions(string text) {
    vector<Option> options;
    std::istringstream lines(text);
    Option opt;
    auto finish=[&](){
        if(!opt.name.empty()) options.push_back(opt);
        opt=Option{};
    };
    for(string line;std::getline(lines,line);) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        size_t split=line.find(" = ");
        if(line.empty()) finish();
        else if(split!=string::npos && token(line.substr(0,split))) {
            finish();
            opt.name=line.substr(0,split);
            opt.value=line.substr(split+3);
        } else if(!opt.name.empty() && token(opt.value)) {
            long long a,b,x;
            char tail;
            if(sscanf(line.c_str(),"Allowed range: %lld - %lld%c",&a,&b,&tail)==2 &&
                sscanf(opt.value.c_str(),"%lld%c",&x,&tail)==1 && a>=INT_MIN && b<=UINT32_MAX && a<=x && x<=b) {
                opt.lo=a; opt.hi=b; opt.editable=true;
            } else if(line.rfind("Allowed values: ",0)==0) {
                std::istringstream list(line.substr(16));
                bool valid=true;
                for(string v;std::getline(list,v,',');) {
                    if(!v.empty() && v[0]==' ') v.erase(0,1);
                    valid&=token(v);
                    opt.values.push_back(v);
                }
                opt.editable=valid && std::find(opt.values.begin(),opt.values.end(),opt.value)!=opt.values.end();
            } else if(line.find("profile ")!=string::npos) opt.scope=line;
        }
    }
    finish();
    return options;
}
inline void enterCli(Controller& fc) {
    fc.guard();
    auto response=fc.io.console("#");
    check(response.find("CLI")!=string::npos,"CLI unavailable");
    fc.cli=true;
}
inline void applyOptions(Controller& fc,const vector<Option>& options,const vector<string>& values) {
    check(fc.cli && options.size()==values.size());
    auto actual=parseOptions(fc.io.console("get"));
    check(actual.size()==options.size(),"CLI changed");
    bool modified=false;
    for(size_t i=0;i<options.size();++i) {
        auto& o=options[i];
        if(o.value==values[i]) continue;
        auto& a=actual[i];
        check(o.name==a.name && o.value==a.value && o.scope==a.scope && a.editable &&
            token(o.name) && token(values[i]) && a.step(values[i],0)==values[i],"CLI changed. Reconnect");
        check(o.name.size()+values[i].size()<54,"CLI command too long");
        modified=true;
    }
    check(modified,"No changes");
    fc.uncertain=true;
    for(size_t i=0;i<options.size();++i) {
        auto& o=options[i];
        if(o.value==values[i]) continue;
        auto res=fc.io.console("set "+o.name+" = "+values[i]);
        auto expect=o.name+" set to "+values[i];
        while(!res.empty() && (res.back()=='\r'||res.back()=='\n')) res.pop_back();
        check(res.size()>=expect.size() && res.compare(res.size()-expect.size(),expect.size(),expect)==0,
              "CLI rejected "+o.name);
    }
    fc.io.console("save",true);
    fc.cli=false; fc.locked=false; fc.uncertain=false;
}
inline string backup(Controller& fc) {
    check(fc.cli);
    string text=fc.io.console("diff all");
    auto first=text.find('\n');
    check(first!=string::npos && text.find("Betaflight")!=string::npos &&
        text.find("save")!=string::npos && text.find("###ERROR")==string::npos,"Incomplete backup");
    text.erase(0,first+1);
    const char* home=getenv("HOME");
    string folder=string(home?home:"/root")+"/Betalight";
    check(mkdir(folder.c_str(),0700)==0 || errno==EEXIST,"Backup folder unavailable");
    string path=folder+"/diff-"+to_string(time(nullptr))+".txt";
    int fd=open(path.c_str(),O_WRONLY|O_EXCL|O_CREAT|O_NOFOLLOW,0600);
    check(fd>=0,"Cannot create file");
    bool ok=write(fd,text.c_str(),text.size())==ssize_t(text.size()) && fsync(fd)==0;
    int rc=close(fd);
    if(!ok||rc) { unlink(path.c_str()); throw Error("Backup failed"); }
    return path;
}
} // namespace bf
