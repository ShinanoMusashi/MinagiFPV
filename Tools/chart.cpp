// Camera-independent diffuse relief for the high resolution hydrangea, before reduction.
#define MINAGI_CHARTS_ONLY
#include "irradiance.cpp"
int main()
{
    constexpr int Side=2048, N=144;
    ifstream f("Bake/Hydrangea.geom",ios::binary);
    uint32_t nv=0,nt=0;
    f.read((char*)&nv,4);f.read((char*)&nt,4);
    if(!f||nv>5000000||nt>10000000)return 1;
    vector<Vertex> mesh(nv);
    vector<unsigned> tris(nt*3);
    f.read((char*)mesh.data(),nv*sizeof(Vertex));
    f.read((char*)tris.data(),nt*12);
    if(!f)return 1;
    RTCDevice d=rtcNewDevice("threads=6");
    RTCScene scene=rtcNewScene(d);
    auto g=rtcNewGeometry(d,RTC_GEOMETRY_TYPE_TRIANGLE);
    rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,mesh.data(),0,sizeof(Vertex),nv);
    rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,tris.data(),0,12,nt);
    rtcCommitGeometry(g);rtcAttachGeometry(scene,g);rtcReleaseGeometry(g);rtcCommitScene(scene);
    if(rtcGetDeviceError(d)!=RTC_ERROR_NONE)return 1;
    vector<float> light(nv);
    vector<thread> threads;
    atomic<uint32_t> next{0};
    for(int i=0;i<6;++i)threads.emplace_back([&]{
        for(;;)
        {
            unsigned first=next.fetch_add(1024);if(first>=nv)break;
            for(unsigned k=first;k<min(nv,first+1024);++k)
            {
                Vec a=mesh[k].n;
                Vec X=a.cross(fabs(a.z)>.92?Vec{0,1,0}:Z).unit(),Y=a.cross(X);
                Vec p=mesh[k].p+a*.00049f;
                float r=(scrambled(k)&65535)*.00009587f;
                float sum=0;
                for(int j=0;j<N;++j)
                {
                    float c=(j+.5f)/N,phi=r+2.39996323f*j;
                    Vec ray=(X*cosf(phi)+Y*sinf(phi))*sqrtf(1.f-c)+a*sqrtf(c);
                    float length=j%3==0?.021f:j%3==1?.082f:.24f;
                    float vis=Open(scene,p,ray,.00053f,length);
                    sum+=vis*(.48f+.52f*ray.z);
                }
                light[k]=clamp(sum/N,.0f,1.f);
            }
        }
    });
    for(auto& w:threads)w.join();
    rtcReleaseScene(scene);rtcReleaseDevice(d);
    vector<float> pixels(Side*Side,-1.f);
    for(unsigned k=0;k<nt;++k)
    {
        const auto i=tris[k*3],j=tris[k*3+1],l=tris[k*3+2];
        auto uv=[&](unsigned x){return Vec{mesh[x].u*Side-.5f,mesh[x].v*Side-.5f,0.f};};
        Vec a=uv(i),b=uv(j),c=uv(l),u=b-a,v=c-a;
        int x0=max(0,int(floorf(min({a.x,b.x,c.x})))),x1=min(Side-1,int(ceilf(max({a.x,b.x,c.x}))));
        int y0=max(0,int(floorf(min({a.y,b.y,c.y})))),y1=min(Side-1,int(ceilf(max({a.y,b.y,c.y}))));
        float det=u.cross(v).z;
        if(fabs(det)<1e-9f)continue;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)
        {
            Vec t{float(x)-a.x,float(y)-a.y,0};
            float s=t.cross(v).z/det,r=u.cross(t).z/det,w=1.f-r-s;
            if(min({r,s,w})>=-.0001f)pixels[y*Side+x]=light[i]*w+light[j]*s+light[l]*r;
        }
    }
    ofstream o("Bake/Hydrangea.light",ios::binary);
    o.write((char*)pixels.data(),pixels.size()*4);
    return o?0:1;
}
