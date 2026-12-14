#pragma once
#include <windows.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <audiopolicy.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
using Microsoft::WRL::ComPtr;
using S = std::wstring;
using std::vector;
bool eq(const S& x, const S& y){return !_wcsicmp(x.c_str(), y.c_str());}
struct Device { S id,name; };
using Devices = vector<Device>;
struct Pair { Device out,in; };
using Pairs=std::array<Pair,2>;
S shortName(S n){
    auto pos=n.find(L" (");
    if(pos!=S::npos && n.back()==L')')return n.substr(pos+2,n.size()-pos-3);
    return n;
}
Device findId(const Devices& list,const S& id){
    for(auto& d:list) if(eq(d.id,id)) return d;
    return {};
}
Device model(const Devices& list, const S& name){
    Device match{};
    for(auto& d:list) if(eq(shortName(d.name),name)){
        if(!match.id.empty())return {};
        match=d;
    }
    return match;
}
// Private Windows PolicyConfig ABI. Only the endpoint setter is invoked.
struct __declspec(uuid("f8679f50-850a-41cf-9c72-430f290290c8")) Policy : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR,WAVEFORMATEX**)=0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR,INT,WAVEFORMATEX**)=0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR)=0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR,WAVEFORMATEX*,WAVEFORMATEX*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR,INT,INT64*,INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR,INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR,void*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR,void*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR,const PROPERTYKEY&,PROPVARIANT*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR,const PROPERTYKEY&,PROPVARIANT*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR,ERole)=0;
};
class __declspec(uuid("870af99c-171d-4f9e-af0d-e63df40c2bc9")) PolicyClient;
struct Audio {
    ComPtr<IMMDeviceEnumerator> api;
    HRESULT init(){
        api.Reset();
        return CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&api));
    }
    static S idOf(IMMDevice* d){
        LPWSTR t=nullptr; S val;
        if(d && SUCCEEDED(d->GetId(&t))){val=t; CoTaskMemFree(t);}
        return val;
    }
    S current(EDataFlow type,ERole role=eConsole){
        ComPtr<IMMDevice> d;
        if(api)api->GetDefaultAudioEndpoint(type,role,&d);
        return idOf(d.Get());
    }
    Device describe(IMMDevice* d){
        Device result{idOf(d),L""};
        ComPtr<IPropertyStore> props;
        PROPVARIANT v{};
        if(d && SUCCEEDED(d->OpenPropertyStore(STGM_READ,&props)) &&
            SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName,&v)) && v.vt==VT_LPWSTR && v.pwszVal)
            result.name=v.pwszVal;
        PropVariantClear(&v);
        return result;
    }
    Devices list(EDataFlow f){
        Devices ds; ComPtr<IMMDeviceCollection> all; UINT n=0;
        if(api && SUCCEEDED(api->EnumAudioEndpoints(f, DEVICE_STATE_ACTIVE,&all)))all->GetCount(&n);
        for(UINT i=0;i<n;i++){
            ComPtr<IMMDevice> d;
            if(SUCCEEDED(all->Item(i,&d)))ds.push_back(describe(d.Get()));
        }
        return ds;
    }
    bool valid(const S& id,EDataFlow flow){
        ComPtr<IMMDevice> dev; ComPtr<IMMEndpoint> ep;
        EDataFlow actual=eAll; DWORD state=0;
        return api && !id.empty() && SUCCEEDED(api->GetDevice(id.c_str(),&dev)) &&
          SUCCEEDED(dev->GetState(&state)) && state==DEVICE_STATE_ACTIVE &&
          SUCCEEDED(dev.As(&ep)) && SUCCEEDED(ep->GetDataFlow(&actual)) && flow==actual;
    }
    static HRESULT policy(ComPtr<Policy>& obj){
        return CoCreateInstance(__uuidof(PolicyClient),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&obj));
    }
    using Inputs=std::array<S,3>;
    Inputs inputs(){
        return {current(eCapture,eConsole),current(eCapture,eMultimedia),current(eCapture,eCommunications)};
    }
    static bool matches(const Inputs& ids,const S& target){
        for(auto& i:ids)if(!eq(i,target))return false;
        return true;
    }
    bool setMic(const S& target,const S& output){
        if(!valid(target,eCapture) || !eq(current(eRender),output))return false;
        auto before=inputs();
        if(matches(before,target))return true;
        ComPtr<Policy> pol;
        if(FAILED(policy(pol)))return false;
        for(int i=0;i<3;i++){
            if(!eq(current(eRender),output))break;
            if(!eq(current(eCapture,ERole(i)),target) &&
               FAILED(pol->SetDefaultEndpoint(target.c_str(),ERole(i)))) break;
        }
        auto after=inputs();
        if(matches(after,target))return true;
        // Restore only roles that this operation changed, leaving outside changes alone.
        for(int i=0;i<3;i++)
            if(!eq(before[i],target) && eq(current(eCapture,ERole(i)),target) && valid(before[i],eCapture))
                pol->SetDefaultEndpoint(before[i].c_str(),ERole(i));
        return false;
    }
};
constexpr UINT AUDIO_EVENT=WM_APP+11;
enum Change { RenderChanged, CaptureChanged, DevicesChanged };
struct Listener final: IMMNotificationClient {
    volatile LONG refs=1;
    HWND wnd;
    explicit Listener(HWND h):wnd(h){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override {
        if(!p)return E_POINTER;
        *p=nullptr;
        if(id!=__uuidof(IUnknown) && id!=__uuidof(IMMNotificationClient))return E_NOINTERFACE;
        *p=static_cast<IMMNotificationClient*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {return InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release() override {
        LONG n=InterlockedDecrement(&refs);if(!n)delete this;return n;
    }
    HRESULT send(Change c){PostMessage(wnd,AUDIO_EVENT,c,0);return S_OK;}
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f,ERole r,LPCWSTR) override {
        if(f==eRender && r!=eCommunications)return send(RenderChanged);
        if(f==eCapture && r!=eMultimedia)return send(CaptureChanged);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD) override {return send(DevicesChanged);}
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override {return send(DevicesChanged);}
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override {return send(DevicesChanged);}
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY key) override {
        if(IsEqualPropertyKey(key,PKEY_Device_FriendlyName))return send(DevicesChanged);
        return S_OK;
    }
};
