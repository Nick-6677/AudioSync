#pragma once
constexpr auto CFG=L"Software\\AudioSync";
constexpr auto RUN=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
S getReg(PCWSTR key,PCWSTR name){
    DWORD bytes=0;
    if(RegGetValue(HKEY_CURRENT_USER,key,name,RRF_RT_REG_SZ,nullptr,nullptr,&bytes) || bytes>65536)return {};
    S data(bytes/2+1,0);
    if(RegGetValue(HKEY_CURRENT_USER,key,name,RRF_RT_REG_SZ,nullptr,data.data(),&bytes))return {};
    data.resize(wcslen(data.c_str()));return data;
}
bool putReg(PCWSTR key,PCWSTR name,const S& value){
    return RegSetKeyValue(HKEY_CURRENT_USER,key,name,REG_SZ,value.c_str(),DWORD(2*(value.size()+1)))==ERROR_SUCCESS;
}
S loginId(){
    HANDLE tok{};TOKEN_STATISTICS info{};DWORD sz=0;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&tok))return {};
    BOOL ok=GetTokenInformation(tok,TokenStatistics,&info,sizeof info,&sz);CloseHandle(tok);
    if(!ok)return {};
    return std::to_wstring(info.AuthenticationId.HighPart)+L"-"+std::to_wstring(info.AuthenticationId.LowPart);
}
S runCmd(){
    wchar_t path[32768]{};GetModuleFileName(nullptr,path,32768);
    return S(L"\"")+path+L"\" --startup";
}
bool startup(bool on){
    if(on)return putReg(RUN,L"AudioSync",runCmd());
    auto rv=RegDeleteKeyValue(HKEY_CURRENT_USER,RUN,L"AudioSync");
    return rv==ERROR_SUCCESS || rv==ERROR_FILE_NOT_FOUND;
}
bool complete(const Pairs& p){
    for(auto& pair:p)if(pair.out.id.empty()||pair.in.id.empty())return false;
    return !eq(p[0].out.id,p[1].out.id);
}
bool loadPairs(Pairs& pairs){
    S data=getReg(CFG,L"Pairs1");size_t from=0;
    for(auto& p:pairs)for(auto d:{&p.out,&p.in})for(auto item:{&d->id,&d->name}){
        size_t pos=data.find(L'\n',from);if(pos==S::npos)return false;
        *item=data.substr(from,pos-from);from=pos+1;
    }
    return complete(pairs);
}
bool savePairs(const Pairs& pairs){
    S data;
    for(auto& p:pairs)for(auto d:{&p.out,&p.in})for(auto item:{d->id,d->name}){
        std::replace(item.begin(),item.end(),L'\n',L' ');data+=item+L"\n";
    }
    return complete(pairs) && putReg(CFG,L"Pairs1",data);
}
