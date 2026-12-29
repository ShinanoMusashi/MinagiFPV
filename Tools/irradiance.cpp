// Stationary skylight visibility on the actual flight geometry, including masked leaves.
// Metres in the baker, centimetres in the game. Runs offline and is not shipped as a plugin.
#include <embree4/rtcore.h>
#include <array>
#include <algorithm>
#include <atomic>
#include <iostream>
#include <fstream>
#include <map>
#include <cmath>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <cstdint>
using namespace std;
struct Vec {
    float x,y,z;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float a)const{return {x*a,y*a,z*a};}
    Vec cross(Vec a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
    float dot(Vec a)const{return x*a.x+y*a.y+z*a.z;}
    Vec unit()const{return *this*(1.f/sqrtf(max(.0000001f,dot(*this))));}
};
struct Vertex{Vec p,n;float u,v;uint32_t c;};
struct Header{char name[32];uint32_t flags,n,m;};
struct Pair{uint8_t ao,sun;};
struct Coverage{
    uint32_t w,h;
    vector<uint8_t> image;
    void Read(const string& name)
    {
        ifstream fs("Bake/"+name+".alpha",ios::binary);
        fs.read((char*)&w,4);fs.read((char*)&h,4);if(!fs||w>8192||h>8192)throw runtime_error(name);
        image.resize(w*h);
        fs.read((char*)image.data(),w*h);
        if(!fs)throw runtime_error(name);
    }
    bool Test(float u,float v)const{
        int x=clamp(int(u*w),0,int(w)-1),y=clamp(int(v*h),0,int(h)-1);
        return image[x+w*y]>=64;
    }
};
struct Mesh {
    Header hd{};
    vector<Vertex> v;
    vector<uint32_t> tr;
    vector<Pair> light;
    const Coverage* opacity=nullptr;
    string key;
    bool leaf=false,ignore=false;
};
static_assert(sizeof(Vertex)==36&&sizeof(Header)==44&&sizeof(Pair)==2);
void Alpha(const RTCFilterFunctionNArguments* args){
    const auto& mesh=*static_cast<Mesh*>(args->geometryUserPtr);
    int W=args->N;
    for(int j=0;j<W;++j){
        if(!args->valid[j])continue;
        auto hit=args->hit;
        const auto* ids=&mesh.tr[3*RTCHitN_primID(hit,W,j)];
        const Vertex &a=mesh.v[ids[0]],&b=mesh.v[ids[1]],&c=mesh.v[ids[2]];
        float u=RTCHitN_u(hit,W,j),v=RTCHitN_v(hit,W,j),f=1-u-v;
        if(!mesh.opacity->Test(a.u*f+b.u*u+c.u*v,a.v*f+b.v*u+c.v*v))args->valid[j]=0;
    }
}
const Vec Light=Vec{-.78f,-.101f,.74f}.unit();
const Vec Z{0,0,1};
static float Open(RTCScene scene,Vec p,Vec d,float a,float b){
    RTCRay ray{};
    ray.org_x=p.x;ray.org_y=p.y;ray.org_z=p.z;
    ray.dir_x=d.x;ray.dir_y=d.y;ray.dir_z=d.z;
    ray.tnear=a;ray.tfar=b;ray.time=0;ray.mask=~0u;
    rtcOccluded1(scene,&ray);
    return ray.tfar>=0?1.f:0.f;
}
static uint32_t scrambled(uint32_t i){i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;return i;}
const float PI=3.14159265358979323846f;
Pair Visibility(RTCScene scene,Mesh& m,size_t n,int samples){
    const Vertex& v=m.v[n];
    if(m.ignore||fabs(v.p.x)>78||fabs(v.p.y)>63)return {211,200};
    bool blade=m.leaf;
    Vec axis=v.n;
    if(blade)axis=(v.n*.26f+Z*.87f).unit();
    else if(axis.dot(axis)<.01f)axis=Z;
    Vec U=axis.cross(fabsf(axis.z)<.90f?Z:Vec{0,1,0}).unit(),V=axis.cross(U);
    const Vec P=v.p+axis*(blade?.010f:.006f);
    float eps=blade?.055f:.011f;
    float sum=0,beam=0;
    float rot=.0000958738f*(scrambled(n)&65535);
    for(int k=0;k<samples;++k){
        float z=(k+.5f)/samples;
        float rq=sqrtf(1.f-z);
        float phase=rot+k*2.399963f;
        Vec d=(U*cosf(phase)+V*sinf(phase))*rq+axis*sqrtf(z);
        float far=k%3==1?.69f:(k%3==2?3.15f:14.f);
        sum+=Open(scene,P,d,eps,far);
    }
    int N=max(4,samples/2);
    const Vec Across=Light.cross(Z).unit(),Right=Light.cross(Across);
    for(int j=0;j<N;++j){
        float rad=sqrtf((j+.5f)/N)*.047f;
        float phase=.48f*rot+j*2.399963f;
        Vec d=Light+(Across*cosf(phase)+Right*sinf(phase))*rad;
        beam+=Open(scene,P,d,eps,44.f);
    }
    return {uint8_t(roundf(255.f*sum/samples)),uint8_t(roundf(255.f*beam/N))};
}
#ifndef MINAGI_CHARTS_ONLY
int main(int argc,char**argv){
    try{
    int rays=argc>=2?max(4,atoi(argv[1])):18;
    int threads=argc>=3?clamp(atoi(argv[2]),1,12):8;
    auto t0=chrono::steady_clock::now();
    auto elapsed=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
    RTCDevice device=rtcNewDevice("threads=8");
    if(!device)throw runtime_error("Embree device");
    RTCScene scene=rtcNewScene(device);
    map<string,Coverage> masks;
    for(auto name:{"Clump","Sprig","Crown","Ivy"})masks[name].Read(name);
    ifstream input("Bake/LightMesh.bin",ios::binary);
    uint32_t magic=0,n=0;
    input.read((char*)&magic,4);input.read((char*)&n,4);
    if(magic!=0x31474e4d||n>=4096)throw runtime_error("input format");
    vector<Mesh> meshes(n);
    for(auto &m:meshes){
        input.read((char*)&m.hd,sizeof(m.hd));
        m.v.resize(m.hd.n);m.tr.resize(m.hd.m);m.light.resize(m.hd.n);
        input.read((char*)m.v.data(),sizeof(Vertex)*m.v.size());input.read((char*)m.tr.data(),4*m.tr.size());
        if(!input)throw runtime_error("geometry");
        for(auto& v:m.v)v.p=v.p*.01f;
        m.key=string(m.hd.name);
        for(auto& [s,l]:masks)if(m.key.find("~"+s)!=string::npos)m.opacity=&l;
        m.leaf=m.opacity||m.key=="Blade~"||m.key=="Fern~"||m.key=="Ajisai~TP06";
        m.ignore=m.key.rfind("Rid",0)==0||m.key=="Far~Crown"||m.key=="Pane~"||m.key=="Letter~"||m.key=="Bed~";
        if(m.ignore)continue;
        auto g=rtcNewGeometry(device,RTC_GEOMETRY_TYPE_TRIANGLE);
        rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,m.v.data(),0,sizeof(Vertex),m.v.size());
        rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,m.tr.data(),0,12,m.tr.size()/3);
        if(m.opacity){
            rtcSetGeometryUserData(g,&m);
            rtcSetGeometryOccludedFilterFunction(g,Alpha);
        }
        rtcCommitGeometry(g);rtcAttachGeometry(scene,g);rtcReleaseGeometry(g);
    }
    uint32_t len=(uint32_t)input.tellg();
    rtcCommitScene(scene);
    if(rtcGetDeviceError(device)!=RTC_ERROR_NONE)throw runtime_error("Embree scene");
    cout<<"ready "<<n<<" groups, "<<rays<<" samples "<<elapsed()<<"s"<<endl;
    struct Batch {size_t group,l,r;};
    vector<Batch> work;
    for(int i=0;i<int(n);++i)for(size_t a=0;a<meshes[i].v.size();a+=2048)work.push_back({size_t(i),a,min(a+2048,meshes[i].v.size())});
    atomic<size_t> cursor{0};
    auto task=[&](){
        for(;;){
            size_t k=cursor.fetch_add(1);if(k>=work.size())break;
            auto batch=work[k];auto& m=meshes[batch.group];
            for(size_t l=batch.l;l<batch.r;++l)m.light[l]=Visibility(scene,m,l,rays);
            if(!(k%400))cout<<"tracing "<<k<<'/'<<work.size()<<"  "<<m.key<<" "<<elapsed()<<"s"<<endl;
        }
    };
    vector<thread> pool;
    for(int i=0;i<threads;++i)pool.emplace_back(task);
    for(auto& thread:pool)thread.join();
    ofstream out("Bake/Light.tmp",ios::binary|ios::trunc);
    out.write("SUN2",4);out.write((char*)&len,4);out.write((char*)&n,4);
    for(auto& m:meshes){
        out.write((char*)&m.hd,sizeof(m.hd));out.write((char*)m.light.data(),2*m.light.size());
    }
    out.close();if(!out)throw runtime_error("light output");
    rtcReleaseScene(scene);rtcReleaseDevice(device);
    cout<<"visibility baked in "<<elapsed()<<" seconds"<<endl;
    return 0;
    }catch(const exception& e){cerr<<e.what()<<endl;return 1;}
}
#endif
