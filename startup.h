#pragma once
#include <taskschd.h>
#include <sddl.h>

// Check the scheduler only during setup, migration and settings changes. The listener
// does not need to connect to Task Scheduler or poll its status.
namespace Logon {
enum class Mode { Off, Enabled, Legacy, NeedsRepair, Unavailable };
struct Text {
    BSTR value;
    explicit Text(PCWSTR s=nullptr):value(s?SysAllocString(s):nullptr){}
    ~Text(){SysFreeString(value);}
    Text(const Text&)=delete;
    Text& operator=(const Text&)=delete;
    operator BSTR() const {return value;}
    S str()const{return value?S(value):S{};}
};
S sid(){
    HANDLE token=nullptr;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return {};
    DWORD size=0;
    GetTokenInformation(token,TokenUser,nullptr,0,&size);
    vector<BYTE> buffer(size);
    bool ok=GetTokenInformation(token,TokenUser,buffer.data(),size,&size)!=FALSE;
    CloseHandle(token);
    PWSTR str=nullptr;
    if(!ok||!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer.data())->User.Sid,&str))return {};
    S result(str); LocalFree(str); return result;
}
S exe(){
    wchar_t path[32768]{};
    DWORD len=GetModuleFileNameW(nullptr,path,32768);
    return len>0&&len<32768?path:L"";
}
S xmlEscape(const S& path){
    S r;
    for(wchar_t c:path){
        if(c==L'&') r+=L"&amp;";
        else if(c==L'<') r+=L"&lt;";
        else if(c==L'>') r+=L"&gt;";
        else r+=c;
    }
    return r;
}
struct Job {
    S user=sid(),path=exe();
    Text name{(L"AudioSync - "+user).c_str()};
    ComPtr<ITaskService> svc;
    ComPtr<ITaskFolder> folder;
    ComPtr<IRegisteredTask> task;
    ComPtr<ITaskDefinition> definition;
    bool legacy() const{
        return !path.empty() && eq(getReg(RUN,L"AudioSync"),L"\""+path+L"\" --startup");
    }
    bool open(){
        VARIANT none{};
        Text root(L"\\");
        if(user.empty()||path.empty()||!name.value||
            FAILED(CoCreateInstance(CLSID_TaskScheduler,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&svc)))||
            FAILED(svc->Connect(none,none,none,none))||
            FAILED(svc->GetFolder(root,&folder)))return false;
        HRESULT hr=folder->GetTask(name,&task);
        if(hr==HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))return true;
        if(FAILED(hr)||!task)return false;
        ComPtr<IRegistrationInfo> info;
        Text src;
        return SUCCEEDED(task->get_Definition(&definition)) &&
               SUCCEEDED(definition->get_RegistrationInfo(&info)) &&
               SUCCEEDED(info->get_Source(&src.value)) &&
               src.str()==L"AudioSync.UserLogon.1";
    }
    bool valid() const{
        if(!task||!definition)return false;
        ComPtr<IActionCollection> actions; ComPtr<IAction> action; ComPtr<IExecAction> run;
        ComPtr<ITriggerCollection> triggers; ComPtr<ITrigger> trigger;
        ComPtr<IPrincipal> principal;
        TASK_LOGON_TYPE logon{}; TASK_RUNLEVEL_TYPE level{};
        TASK_TRIGGER_TYPE2 kind{};
        Text bin,args;
        LONG count=0; VARIANT_BOOL enabled=VARIANT_FALSE;
        return SUCCEEDED(task->get_Enabled(&enabled)) && enabled &&
            SUCCEEDED(definition->get_Principal(&principal)) &&
            SUCCEEDED(principal->get_LogonType(&logon)) && logon==TASK_LOGON_INTERACTIVE_TOKEN &&
            SUCCEEDED(principal->get_RunLevel(&level)) && level==TASK_RUNLEVEL_LUA &&
            SUCCEEDED(definition->get_Triggers(&triggers)) &&
            SUCCEEDED(triggers->get_Count(&count)) && count==1 &&
            SUCCEEDED(triggers->get_Item(1,&trigger)) &&
            SUCCEEDED(trigger->get_Enabled(&enabled)) && enabled &&
            SUCCEEDED(trigger->get_Type(&kind)) && kind==TASK_TRIGGER_LOGON &&
            SUCCEEDED(definition->get_Actions(&actions)) &&
            SUCCEEDED(actions->get_Count(&count)) && count==1 &&
            SUCCEEDED(actions->get_Item(1,&action)) && SUCCEEDED(action.As(&run)) &&
            SUCCEEDED(run->get_Path(&bin.value)) && eq(bin.str(),path) &&
            SUCCEEDED(run->get_Arguments(&args.value)) && args.str()==L"--startup";
    }
    bool create(){
        // Interactive user only. No credentials, elevation, battery restriction
        // or execution time cutoff. Wait for desktop and audio services.
        S xml=S(LR"(<Task version="1.2" xmlns="http://schemas.microsoft.com/windows/2004/02/mit/task">
 <RegistrationInfo><Source>AudioSync.UserLogon.1</Source><Author>AudioSync</Author>
 <Description>登录 Windows 后在托盘启动 AudioSync，可在软件的偏好设置中关闭。</Description></RegistrationInfo>
 <Triggers><LogonTrigger><Delay>PT10S</Delay><UserId>)")+user+LR"(</UserId></LogonTrigger></Triggers>
 <Principals><Principal id="Author"><UserId>)"+user+LR"(</UserId><LogonType>InteractiveToken</LogonType>
 <RunLevel>LeastPrivilege</RunLevel></Principal></Principals>
 <Settings><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>
 <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>
 <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>
 <StartWhenAvailable>true</StartWhenAvailable><ExecutionTimeLimit>PT0S</ExecutionTimeLimit></Settings>
 <Actions Context="Author"><Exec><Command>)"+xmlEscape(path)+LR"(</Command>
 <Arguments>--startup</Arguments></Exec></Actions></Task>)";
        VARIANT none{},who{};
        Text id(user.c_str()),data(xml.c_str());
        who.vt=VT_BSTR;who.bstrVal=id.value;
        ComPtr<IRegisteredTask> created;
        if(FAILED(folder->RegisterTask(name,data,task?TASK_UPDATE:TASK_CREATE,who,none,
                   TASK_LOGON_INTERACTIVE_TOKEN,none,&created)))return false;
        task=created;definition.Reset();
        return SUCCEEDED(task->get_Definition(&definition))&&valid();
    }
};
Mode read(){
    Job j;
    if(!j.open())return Mode::Unavailable;
    if(j.valid())return Mode::Enabled;
    if(j.legacy())return Mode::Legacy;
    return j.task?Mode::NeedsRepair:Mode::Off;
}
bool retireRunValue(const Job& j){
    if(!j.legacy())return true;
    auto hr=RegDeleteKeyValueW(HKEY_CURRENT_USER,RUN,L"AudioSync");
    return hr==ERROR_SUCCESS || hr==ERROR_FILE_NOT_FOUND;
}
void finishMigration(){
    // Only after a confirmed startup with the matching task, in this user's
    // own registry view. Never change the Windows startup approval policy.
    Job j;
    if(j.legacy() && j.open() && j.valid())retireRunValue(j);
}
bool change(bool enable){
    Job j;
    if(!j.open())return false;
    if(enable){
        if(!j.valid()&&!j.create())return false;
    }else if(j.task&&FAILED(j.folder->DeleteTask(j.name,0)))return false;
    // Retire only this executable's old Run value.
    if(!retireRunValue(j))return false;
    return read()==(enable?Mode::Enabled:Mode::Off);
}
}
