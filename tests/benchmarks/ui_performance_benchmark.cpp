// Opt-in end-to-end UI benchmark. No instrumentation is added to production paths.
#include "components/virtuallist.h"
#include "components/scrollview.h"
#include "components/markdown.h"
#include "components/slider.h"
#include "components/input.h"
#include "core/dsl_runtime.h"
#if defined(EUI_RENDER_BACKEND_OPENGL)
#include <glad/glad.h>
#else
#include <vulkan/vulkan.h>
#endif
#if defined(EUI_WINDOW_BACKEND_SDL2)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#if defined(EUI_RENDER_BACKEND_VULKAN)
#include <SDL_vulkan.h>
#endif
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#endif
#include <chrono>
#include <array>
#include <thread>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <numeric>
#include <cstdlib>
#include <ctime>

using Clock = std::chrono::steady_clock;
static double ms(Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b-a).count(); }
static double cpuSeconds() {
#ifdef _WIN32
    FILETIME c{}, e{}, k{}, u{}; GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
    ULARGE_INTEGER x{}, y{}; x.LowPart=k.dwLowDateTime; x.HighPart=k.dwHighDateTime;
    y.LowPart=u.dwLowDateTime; y.HighPart=u.dwHighDateTime;
    return (x.QuadPart+y.QuadPart)/1e7;
#else
    return double(std::clock())/CLOCKS_PER_SEC;
#endif
}
struct Telemetry {
    std::vector<double> gpu, dedicated, shared, working, privateBytes;
#ifdef _WIN32
    PDH_HQUERY query{}; PDH_HCOUNTER engines{}, dedicatedCounter{}, sharedCounter{};
    Telemetry() {
        if(PdhOpenQueryW(nullptr,0,&query)!=ERROR_SUCCESS) return;
        PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&engines);
        PdhAddEnglishCounterW(query,L"\\GPU Process Memory(*)\\Dedicated Usage",0,&dedicatedCounter);
        PdhAddEnglishCounterW(query,L"\\GPU Process Memory(*)\\Shared Usage",0,&sharedCounter);
        PdhCollectQueryData(query);
    }
    ~Telemetry() { if(query) PdhCloseQuery(query); }
    void counter(PDH_HCOUNTER c, std::vector<double>& output, bool maximum) {
        if(!c) return;
        DWORD bytes=0,count=0;
        if(PdhGetFormattedCounterArrayW(c,PDH_FMT_DOUBLE|PDH_FMT_NOCAP100,&bytes,&count,nullptr)!=PDH_MORE_DATA) return;
        std::vector<unsigned char> buffer(bytes);
        auto* items=reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
        if(PdhGetFormattedCounterArrayW(c,PDH_FMT_DOUBLE|PDH_FMT_NOCAP100,&bytes,&count,items)!=ERROR_SUCCESS) return;
        const auto token=L"pid_"+std::to_wstring(GetCurrentProcessId())+L"_";
        double value=0; bool valid=false;
        for(DWORD i=0;i<count;++i) {
            if(std::wstring(items[i].szName).find(token)==std::wstring::npos) continue;
            const auto& v=items[i].FmtValue;
            if(v.CStatus!=PDH_CSTATUS_VALID_DATA && v.CStatus!=PDH_CSTATUS_NEW_DATA) continue;
            value=maximum?std::max(value,v.doubleValue):value+v.doubleValue; valid=true;
        }
        if(valid) output.push_back(value);
    }
    void sample(bool includeGpu = true) {
        if(query && PdhCollectQueryData(query)==ERROR_SUCCESS) {
            if(includeGpu)counter(engines,gpu,true);
            counter(dedicatedCounter,dedicated,false); counter(sharedCounter,shared,false);
        }
        PROCESS_MEMORY_COUNTERS_EX m{}; m.cb=sizeof(m);
        if(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m))) {
            working.push_back(double(m.WorkingSetSize)); privateBytes.push_back(double(m.PrivateUsage));
        }
    }
#else
    void sample(bool = true) {}
#endif
};
static double percentile(std::vector<double> a,double q) {
    if(a.empty()) return 0; std::sort(a.begin(),a.end()); return a[std::min(a.size()-1,std::size_t(std::ceil(q*a.size())-1))];
}
static void summary(std::ostream& out,const std::vector<double>& a) {
    if(a.empty()) { out<<"null"; return; }
    out<<"{\"n\":"<<a.size()<<",\"mean\":"<<std::accumulate(a.begin(),a.end(),0.)/a.size()
       <<",\"p50\":"<<percentile(a,.5)<<",\"p95\":"<<percentile(a,.95)<<",\"p99\":"<<percentile(a,.99)
       <<",\"max\":"<<*std::max_element(a.begin(),a.end())<<"}";
}
static std::string escaped(const std::string& s) {
    std::string r; for(char c:s) { if(c=='"'||c=='\\') r+='\\'; if(c=='\n') r+="\\n"; else r+=c; } return r;
}
static std::size_t nodeCount(const core::dsl::Element& e) {
    std::size_t n=1; for(const auto& c:e.children) n+=nodeCount(*c); return n;
}
struct Scene {
    std::string name; int count; float width,height; double offset=0; int frame=0,callbacks=0,rows=0;
    eui::Signal<float> slider{.5f}; eui::Signal<std::string> input{std::string("benchmark")};
    std::string markdown; core::dsl::Ui* current=nullptr; bool uncached=false;
    Scene(std::string n,int c,float w,float h,bool bypass):name(std::move(n)),count(c),width(w),height(h),uncached(bypass) {
        if(name=="markdown") for(int i=0;i<count;++i)
            markdown+="# Section "+std::to_string(i)+"\n\nEnglish and 中文文本 **bold** `code` wrapped paragraph with repeated words and numbers 0123456789.\n\n- list item\n- another entry\n\n";
        if(name=="virtual_jump") offset=double(count)*32*.9;
    }
    void label(core::dsl::Ui& ui,const std::string& id,float x,float y,float w,const std::string& s,bool alt=false) {
        const std::string key = !uncached ? "" : name=="text_dynamic" ? "benchmark.dynamic."+std::to_string(frame) : "benchmark.dynamic";
        ui.text(id).position(x,y).size(w,20).dirtyKey(key).text(s).fontSize(13).color(alt?core::Color{.9f,.3f,.2f,1}:core::Color{.9f,.9f,.9f,1}).build();
    }
    void rect(core::dsl::Ui& ui,const std::string& id,float x,float y,float w,float h,bool interactive=false) {
        auto b=ui.rect(id).position(x,y).size(w,h).dirtyKey(uncached?"benchmark.dynamic":"").radius(3).color({.15f,.4f,.7f,1});
        if(interactive) b.hoverColor({.9f,.3f,.1f,1}).smoothStates(name!="hover_instant").transition(0).onClick([this]{++callbacks;});
        b.build();
    }
    void compose(core::dsl::Runtime& rt) {
        const auto editor = [&](auto& ui, const auto&) {
            components::input(ui,"input").position(20,20).size(width-40,40).bind(input).transition(0).build();
        };
        if(name=="input_local" && current && rt.recomposeRoot("editor",editor)) return;
        rows=0;
        rt.compose("benchmark",width,height,[&](auto& ui,const auto&) {
            current=&ui;
            ui.stack("root").size(width,height).clip().content([&]{
                if(name=="empty") {
                    // Context/observer baseline with no UI primitives.
                } else if(name=="virtual" || name=="virtual_jump") {
                    components::virtualList(ui,"list").size(width,height).itemCount(count).rowHeight(32).offset(offset)
                        .overscanViewports(1).transition(0).onPreciseChange([this](double v){offset=v;++callbacks;})
                        .row([&](auto& u,const auto& id,std::int64_t i,float w,float h){
                            ++rows; rect(u,id+".bg",0,0,w,h-2);
                            label(u,id+".label",8,4,w-16,"Row "+std::to_string(i)+" / 中文列表");
                        }).build();
                } else if(name=="list") {
                    components::scrollView(ui,"list").size(width,height).contentHeight(count*32.f).offset(offset).transition(0)
                        .onChange([this](float v){offset=v;++callbacks;}).content([&](auto& u,float w,float){
                            for(int i=0;i<count;++i) { const auto id="r"+std::to_string(i); ++rows;
                                rect(u,id,0,i*32.f,w,30); label(u,id+"t",8,i*32.f+4,w-16,"Row "+std::to_string(i)+" / 中文列表"); }
                        }).build();
                } else if(name=="markdown") {
                    const float total=components::MarkdownBuilder::estimateHeight(markdown,width-24,components::MarkdownStyle{});
                    components::scrollView(ui,"list").size(width,height).contentHeight(total).offset(offset).composeOnScrollOffsetChange().transition(0)
                        .onChange([this](float v){offset=v;++callbacks;}).content([&](auto& u,float w,float h){
                            components::markdown(u,"md").width(w).markdown(markdown).viewport(offset,h).build();
                        }).build();
                } else {
                    const int cols=std::max(1,int(std::ceil(std::sqrt(double(count)*width/height))));
                    const float cw=width/cols, ch=height/std::max(1,int(std::ceil(double(count)/cols)));
                    auto drawRect=[&](int i){rect(ui,"r"+std::to_string(i),(i%cols)*cw,(i/cols)*ch,cw-1,ch-1,name=="hover"||name=="hover_instant"||name=="click");};
                    auto drawText=[&](int i){label(ui,"t"+std::to_string(i),(i%cols)*cw,(i/cols)*ch,std::max(cw,100.f),
                        (name=="text_dynamic"?(frame%2?"B ":"A "):"Text ")+std::to_string(i)+(name=="text_dynamic"?" / "+std::to_string(frame):" / 中文"),name=="text_color" && (i%2));};
                    for(int i=0;i<count;++i) {
                        if(name.rfind("text",0)==0) drawText(i);
                        else if(name=="mixed") {drawRect(i);drawText(i);}
                        else if(name=="polygon") ui.polygon("p"+std::to_string(i)).position((i%cols)*cw,(i/cols)*ch).size(cw,ch)
                            .dirtyKey(uncached?"benchmark.dynamic":"").points({{0,0},{cw-1,0},{cw*.5f,ch-1}}).color({.2f,.5f,.8f,1}).build();
                        else drawRect(i);
                    }
                    if(name=="grouped") for(int i=0;i<count;++i) drawText(i);
                    if(name=="drag") components::slider(ui,"slider").position(20,20).size(width-40,40).bind(slider).transition(0).build();
                    if(name=="input") components::input(ui,"input").position(20,20).size(width-40,40).bind(input).transition(0).build();
                }
            }).build();
            if(name=="input_local") ui.stack("editor").size(width,height).clip().content([&]{
                editor(ui,core::dsl::Screen{width,height});
            }).build();
        });
    }
    bool forceCompose() const { return name=="recompose"||name=="text_dynamic"||name=="virtual_jump"; }
    bool fullPaint() const { return name=="rects"||name.rfind("text",0)==0||name=="mixed"||name=="grouped"||name=="polygon"; }
    void inject(core::window::Handle window) {
        if(name=="virtual_jump") offset=double(count)*32*(.1+.8*((frame%101)/100.));
        else if(name=="virtual"||name=="list"||name=="markdown") {
            core::queuePointerMotion(window,width*.5,height*.5,{},{});
            core::queueScrollInput(window,0,(frame%400<200)?-1:1);
        } else if(name=="hover"||name=="hover_instant"||name=="click") {
            // Sweep both axes instead of repeatedly hitting one cached target.
            double x=1+(frame*37)%std::max(2,int(width-2)), y=1+(frame*53)%std::max(2,int(height-2));
            core::queuePointerMotion(window,x,y,{},{});
            if(name=="click") {
                core::queuePointerButton(window,x,y,core::PointerButton::Left,core::PointerAction::Press,{});
                core::queuePointerButton(window,x,y,core::PointerButton::Left,core::PointerAction::Release,{});
            }
        } else if(name=="drag") {
            if(frame%120==0) core::queuePointerButton(window,30,40,core::PointerButton::Left,core::PointerAction::Press,{});
            core::PointerButtons buttons; buttons.set(core::PointerButton::Left,true);
            core::queuePointerMotion(window,30+(frame%120)*(width-60)/120,40,buttons,{});
            if(frame%120==119) core::queuePointerButton(window,width-30,40,core::PointerButton::Left,core::PointerAction::Release,{});
        } else if(name=="input"||name=="input_local") {
            if(frame==0) {
                core::queuePointerButton(window,60,40,core::PointerButton::Left,core::PointerAction::Press,{});
                core::queuePointerButton(window,60,40,core::PointerButton::Left,core::PointerAction::Release,{});
            }
            core::queueTextInput(window,"x");
        }
        ++frame;
    }
};
int main(int argc,char** argv) {
    std::string name="rects",output; int count=1000,minFrames=120,warmup=30,width=1280,height=720,pace=0; double seconds=2; bool visible=true,uncached=false;
    for(int i=1;i<argc;++i) {
        const std::string a=argv[i]; auto value=[&](){if(i+1>=argc){std::cerr<<"missing "<<a;std::exit(2);}return std::string(argv[++i]);};
        if(a=="--scene") name=value(); else if(a=="--count") count=std::stoi(value()); else if(a=="--frames") minFrames=std::stoi(value());
        else if(a=="--warmup") warmup=std::stoi(value()); else if(a=="--seconds") seconds=std::stod(value()); else if(a=="--output") output=value();
        else if(a=="--width") width=std::stoi(value()); else if(a=="--height") height=std::stoi(value()); else if(a=="--pace") pace=std::stoi(value());
        else if(a=="--hidden") visible=false; else if(a=="--uncached") uncached=true; else {std::cerr<<"unknown argument "<<a;return 2;}
    }
    const std::vector<std::string> scenes={"empty","rects","recompose","idle","hover","hover_instant","click","polygon","text","text_color","text_dynamic","mixed","grouped","virtual","virtual_jump","list","markdown","drag","input","input_local"};
    if(count<1||width<64||height<64||minFrames<1||warmup<0||seconds<0||pace<0||std::find(scenes.begin(),scenes.end(),name)==scenes.end()) return 2;
    core::render::initializeRenderBackendLoader();
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_SetMainReady(); if(SDL_Init(SDL_INIT_VIDEO)!=0) return 3;
#else
    if(!glfwInit()) {std::cerr<<"window library initialization failed\n";return 3;}
#endif
    core::window::WindowCreateRequest request; request.width=width;request.height=height;request.title="EUI performance benchmark";
    request.visible=visible;request.highDpi=false;request.renderApi=core::render::windowRenderApi();
    auto window=core::window::createWindow(request);
    if(!window) {std::cerr<<"window creation failed\n";return 3;}
    auto backend=core::render::createRenderBackend(window); if(!backend||!backend->initialize()) {std::cerr<<"render backend initialization failed\n";return 3;}
    backend->makeCurrent();
#if defined(EUI_RENDER_BACKEND_OPENGL)
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_GL_SetSwapInterval(0); SDL_GL_GetDrawableSize(static_cast<SDL_Window*>(window),&width,&height);
#else
    glfwSwapInterval(0);glfwGetFramebufferSize(static_cast<GLFWwindow*>(window),&width,&height);
#endif
    const std::string renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* api="opengl";
#else
    // Record actual drawable dimensions on Vulkan as well as OpenGL.
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_Vulkan_GetDrawableSize(static_cast<SDL_Window*>(window),&width,&height);
#else
    glfwGetFramebufferSize(static_cast<GLFWwindow*>(window),&width,&height);
#endif
    auto info=backend->gpuDeviceInfo(); VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(reinterpret_cast<VkPhysicalDevice>(info.physicalDevice),&props);
    const std::string renderer=props.deviceName;const char* api="vulkan";
#endif
#if defined(EUI_WINDOW_BACKEND_SDL2)
    const char* windowApi="sdl2";
#else
    const char* windowApi="glfw";
#endif
    core::TextPrimitive::setDefaultFontFiles(std::string(EUI_TEST_SOURCE_DIR)+"/assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf",{});
    std::ofstream file; if(!output.empty()) {file.open(output);if(!file) return 4;} std::ostream& out=output.empty()?std::cout:file;
    {
    core::render::ScopedRenderBackend scope(*backend);core::dsl::Runtime runtime;if(!runtime.initialize(window)) return 3;
    Scene scene(name,count,float(width),float(height),uncached);
    auto cold=Clock::now();scene.compose(runtime);double coldCompose=ms(cold,Clock::now());
    std::vector<double> compose,update,render,present,work,gpuMs,pacing,totalFrame;
    std::vector<double> vkFenceWait,vkAcquire,vkSubmit,vkQueuePresent;
    std::vector<std::vector<double>> raw; // rows: compose,update,render,present,total (without pacing)
    std::uint64_t dynamicPrevious=0,dynamicLast=0; int dynamicChecks=0;
    double rectDraws=0,textDraws=0,textBatches=0,vertices=0,mixedRects=0,textUploadBytes=0,dirtyPixels=0,fullPaints=0,painted=0,composed=0,polygons=0,layerHits=0,layerRebuilds=0;
#if defined(EUI_RENDER_BACKEND_OPENGL)
    constexpr int queryCount=16; GLuint queries[queryCount]{};bool pending[queryCount]{};
    bool gpuTimers=glGenQueries&&glGetQueryObjectui64v; if(gpuTimers) glGenQueries(queryCount,queries);
    auto collectQuery=[&](int slot,bool wait){if(!pending[slot])return;GLint ready=0;glGetQueryObjectiv(queries[slot],GL_QUERY_RESULT_AVAILABLE,&ready);
        if(ready||wait){GLuint64 ns=0;glGetQueryObjectui64v(queries[slot],GL_QUERY_RESULT,&ns);gpuMs.push_back(ns/1e6);pending[slot]=false;}};
#endif
    auto step=[&](bool measured,int index) {
#if defined(EUI_WINDOW_BACKEND_SDL2)
        SDL_Event event;while(SDL_PollEvent(&event)){}
#else
        glfwPollEvents();
#endif
#if defined(EUI_RENDER_BACKEND_OPENGL)
        int slot=index%queryCount;if(measured&&gpuTimers) collectQuery(slot,false);
#endif
        auto t0=Clock::now();scene.inject(window);auto t1=Clock::now();bool changed=runtime.update(window,1.f/120,1,1);auto t2=Clock::now();
        bool globalCompose=core::platform::consumeUiUpdate();
        bool didCompose=scene.forceCompose()||runtime.composeRequested()||globalCompose;
        if(didCompose) scene.compose(runtime);auto t3=Clock::now();
        // Match dsl_app_impl: synchronize newly composed nodes before rendering.
        // Otherwise instances may be stale and changed text can skip painting.
        if(didCompose){runtime.requestFullPaint();changed=runtime.update(window,0,1,1)||changed;}
        auto synchronized=Clock::now();
        if(scene.fullPaint()) runtime.requestFullPaint();
        // update() returns and consumes paintRequested_. Preserve both updates'
        // results, as the application's MainWindowRuntime does.
        bool paint=changed||runtime.paintRequested();auto t4=synchronized,t5=synchronized;
        if(paint) {
            backend->beginFrame({window,core::window::nativeWindowInfo(window),width,height,1});
#if defined(EUI_RENDER_BACKEND_OPENGL)
            bool query=measured&&gpuTimers&&!pending[slot];if(query) glBeginQuery(GL_TIME_ELAPSED,queries[slot]);
#endif
            runtime.render(width,height,1,{.035f,.04f,.05f,1});
#if defined(EUI_RENDER_BACKEND_OPENGL)
            if(query){glEndQuery(GL_TIME_ELAPSED);pending[slot]=true;}
            if(!measured && name=="text_dynamic") {
                // Pixel oracle outside measured frames: the leading A/B glyph
                // must actually change, rather than only changing DSL strings.
                std::array<unsigned char,12*20*4> pixels{};
                glReadPixels(0,height-20,12,20,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                dynamicPrevious=dynamicLast;dynamicLast=1469598103934665603ull;
                for(auto value:pixels){dynamicLast^=value;dynamicLast*=1099511628211ull;}
                ++dynamicChecks;
            }
#endif
            t4=Clock::now();backend->present();t5=Clock::now();
            if(measured){const auto& s=core::render::currentRenderFrameStats();
                rectDraws+=s.rectDraws;textDraws+=s.textDraws;textBatches+=s.textBatchFlushes;vertices+=s.textBatchVertices;
                mixedRects+=s.mixedRectInstances;textUploadBytes+=static_cast<double>(s.textBatchUploadBytes);
#if defined(EUI_RENDER_BACKEND_VULKAN)
                vkFenceWait.push_back(s.backendFenceWaitMs);vkAcquire.push_back(s.backendAcquireMs);
                vkSubmit.push_back(s.backendSubmitMs);vkQueuePresent.push_back(s.backendPresentWaitMs);
                if(s.backendGpuTimingAvailable)gpuMs.push_back(s.backendGpuRenderMs);
#endif
                dirtyPixels+=s.dirtyPixels;fullPaints+=s.fullPaint;polygons+=s.polygonDraws;
                layerHits+=s.retainedLayerHits;layerRebuilds+=s.retainedLayerRebuilds;++painted;}
        }
        double delay=0;
        if(pace>0){auto target=t0+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1./pace));auto start=Clock::now();
            std::this_thread::sleep_until(target);delay=ms(start,Clock::now());}
        if(measured){compose.push_back(ms(t2,t3));update.push_back(ms(t1,t2)+ms(t3,synchronized));render.push_back(ms(synchronized,t4));present.push_back(ms(t4,t5));
            work.push_back(ms(t0,t5));pacing.push_back(delay);totalFrame.push_back(ms(t0,Clock::now()));composed+=didCompose;
            raw.push_back({ms(t2,t3),ms(t1,t2)+ms(t3,synchronized),ms(synchronized,t4),ms(t4,t5),ms(t0,t5)});}
    };
    auto first=Clock::now();step(false,0);double firstFrame=ms(first,Clock::now());
    for(int i=0;i<warmup;++i) step(false,i);
#if defined(EUI_RENDER_BACKEND_OPENGL)
    if(name=="text_dynamic" && warmup>=2 && dynamicPrevious==dynamicLast) {
        std::cerr<<"Dynamic text pixels did not change\n";return 5;
    }
#endif
#if defined(EUI_RENDER_BACKEND_OPENGL)
    glFinish();
#else
    vkDeviceWaitIdle(reinterpret_cast<VkDevice>(backend->gpuDeviceInfo().device));
#endif
    Telemetry telemetry;telemetry.sample();telemetry.gpu.clear();
    const auto start=Clock::now();const double cpuStart=cpuSeconds();auto lastSample=start;int frames=0;
    std::vector<std::vector<double>> memoryTrace;
    auto memorySample=[&](bool final=false){telemetry.sample(!final);if(!telemetry.working.empty())memoryTrace.push_back({ms(start,Clock::now()),telemetry.working.back(),telemetry.privateBytes.back(),telemetry.shared.empty()?-1:telemetry.shared.back()});};
    do {step(true,frames++);auto now=Clock::now();if(ms(lastSample,now)>=500){memorySample();lastSample=Clock::now();}}
    while(frames<minFrames||ms(start,Clock::now())<seconds*1000);
#if defined(EUI_RENDER_BACKEND_OPENGL)
    for(int i=0;i<queryCount;++i) collectQuery(i,true);if(gpuTimers)glDeleteQueries(queryCount,queries);
#else
    vkDeviceWaitIdle(reinterpret_cast<VkDevice>(backend->gpuDeviceInfo().device));
#endif
    const double elapsed=ms(start,Clock::now()),cpu=cpuSeconds()-cpuStart;memorySample(true);
    std::size_t nodes=0;for(const auto& root:scene.current->roots())nodes+=nodeCount(*root);
    out<<std::fixed<<std::setprecision(6)<<"{\"schema\":4,\"scene\":\""<<name<<"\",\"count\":"<<count<<",\"backend\":\""<<api<<"\",\"window\":\""<<windowApi
       <<"\",\"renderer\":\""<<escaped(renderer)<<"\",\"width\":"<<width<<",\"height\":"<<height<<",\"visible\":"<<(visible?"true":"false")
       <<",\"uncached\":"<<(uncached?"true":"false")<<",\"pace_hz\":"<<pace<<",\"warmup_frames\":"<<warmup<<",\"frames\":"<<frames<<",\"elapsed_ms\":"<<elapsed<<",\"cpu_seconds\":"<<cpu
       <<",\"cpu_one_core_percent\":"<<cpu/(elapsed/1000)*100<<",\"logical_processors\":"<<std::max(1u,std::thread::hardware_concurrency())
       <<",\"cpu_machine_percent\":"<<cpu/(elapsed/1000)*100/std::max(1u,std::thread::hardware_concurrency())
       <<",\"cold_compose_ms\":"<<coldCompose<<",\"first_frame_ms\":"<<firstFrame<<",\"nodes\":"<<nodes<<",\"rows\":"<<scene.rows
       <<",\"callbacks\":"<<scene.callbacks<<",\"offset\":"<<scene.offset<<",\"slider_value\":"<<scene.slider.get()<<",\"input_bytes\":"<<scene.input.get().size()
       <<",\"painted_frames\":"<<painted<<",\"composed_frames\":"<<composed<<",\"rect_draws_per_frame\":"<<rectDraws/frames
       <<",\"polygon_draws_per_frame\":"<<polygons/frames<<",\"text_draws_per_frame\":"<<textDraws/frames<<",\"text_batches_per_frame\":"<<textBatches/frames
       <<",\"mixed_rects_per_frame\":"<<mixedRects/frames
       <<",\"text_vertices_per_frame\":"<<vertices/frames<<",\"text_batch_upload_bytes_per_frame\":"<<textUploadBytes/frames
       <<",\"dirty_pixels_per_frame\":"<<dirtyPixels/frames<<",\"full_paints\":"<<fullPaints
       <<",\"layer_hits_per_frame\":"<<layerHits/frames<<",\"layer_rebuilds_per_frame\":"<<layerRebuilds/frames;
    out<<",\"simulation_step_ms\":"<<1000./120<<",\"dynamic_pixel_checks\":"<<dynamicChecks<<",\"dynamic_pixels_changed\":";
    if(dynamicChecks>=2)out<<(dynamicPrevious!=dynamicLast?"true":"false");else out<<"null";
    auto field=[&](const char* key,const auto& values){out<<",\""<<key<<"\":";summary(out,values);};
    field("compose_ms",compose);field("update_ms",update);field("render_submit_ms",render);field("present_ms",present);field("work_ms",work);
    field("vulkan_fence_wait_ms",vkFenceWait);field("vulkan_acquire_ms",vkAcquire);field("vulkan_submit_ms",vkSubmit);field("vulkan_queue_present_ms",vkQueuePresent);
    field("frame_with_pacing_ms",totalFrame);field("gpu_render_ms",gpuMs);field("gpu_engine_max_percent",telemetry.gpu);
    field("working_set_bytes",telemetry.working);field("private_bytes",telemetry.privateBytes);field("gpu_dedicated_bytes",telemetry.dedicated);field("gpu_shared_bytes",telemetry.shared);
    auto matrix=[&](const char* key,const auto& data){out<<",\""<<key<<"\":[";for(std::size_t i=0;i<data.size();++i){if(i)out<<',';out<<'[';for(std::size_t j=0;j<data[i].size();++j){if(j)out<<',';out<<data[i][j];}out<<']';}out<<']';};
    matrix("raw_frame_ms",raw);matrix("memory_trace_ms_ws_private_shared",memoryTrace);out<<"}\n";
    runtime.shutdown();
    }
    backend.reset();core::releaseInputQueue(window);core::window::destroyWindow(window);
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_Quit();
#else
    glfwTerminate();
#endif
    return 0;
}
