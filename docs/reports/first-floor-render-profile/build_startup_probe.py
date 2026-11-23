"""Refine only first-frame framebuffer calls; reuse the detailed profile objects."""
from pathlib import Path
import difflib,hashlib,json,shlex,subprocess
root=Path(__file__).resolve().parents[3];report=Path(__file__).resolve().parent;build=root/'build'
work=Path('/tmp/deathward-first-floor-render-profile')
manifest=json.loads((report/'build.json').read_text())
original=(work/'PostProcess.cpp').read_text()
helper=r'''
#include <iostream>
#include <cstdlib>
#include <GL/gl.h>
#include <type_traits>
namespace {
template<class F> auto startupCall(const char *name,int width,int height,F&& fn) {
    const auto start=std::chrono::steady_clock::now();
    const auto log=[&]{if(floorProfile::current.number==0)std::cout<<"STARTUP_CALL name="<<name<<" width="<<width<<" height="<<height<<" ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<'\n';};
    if constexpr(std::is_void_v<decltype(fn())>){fn();log();}
    else {auto result=fn();log();return result;}
}
}
'''
source=helper+original
start=source.index('RenderTexture2D target(');end=source.index('void screenQuad(',start)
part=source[start:end]
part=part.replace('    RenderTexture2D result{};', '    if(floorProfile::current.number==0 && std::getenv("DW_PROFILE_SYNC_TARGETS")) startupCall("sync_before_target",width,height,[]{glFinish();});\n    RenderTexture2D result{};',1)
for expression,name in [('rlLoadFramebuffer()','framebuffer_create'),('rlLoadTexture(nullptr, width, height, format, 1)','color_texture'),('loadDepthTexture(width, height)','depth_texture'),('rlFramebufferComplete(result.id)','complete'),('SetTextureFilter(result.texture, TEXTURE_FILTER_BILINEAR)','filter'),('SetTextureWrap(result.texture, TEXTURE_WRAP_CLAMP)','wrap')]:
 assert part.count(expression)==1,expression
 part=part.replace(expression,'startupCall("'+name+'",width,height,[&]{return '+expression+';})')
source=source[:start]+part+source[end:]
# The helper needs the profile declarations before its definition.
source='#include "'+str(report/'Profile.hpp')+'"\n'+source
f=work/'PostProcess-startup.cpp';f.write_text(source)
(report/'startup-instrumentation.diff').write_text(''.join(difflib.unified_diff(original.splitlines(True),source.splitlines(True),fromfile='profile/PostProcess.cpp',tofile='startup/PostProcess.cpp')))
obj=work/'PostProcess-startup.o';binary=work/'deathward-startup-profile';flags=manifest['flags']
with (report/'startup-build.log').open('w') as log:
 subprocess.run(['/usr/bin/c++',*flags['CXX_DEFINES'],*flags['CXX_INCLUDES'],*flags['CXX_FLAGS'],'-c',str(f),'-o',str(obj)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
 link=manifest['link'].copy();link[link.index(str(work/'PostProcess.o'))]=str(obj);link[link.index('-o')+1]=str(binary)
 subprocess.run(link,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
(report/'startup-build.json').write_text(json.dumps({'binary':str(binary),'binary_sha256':hashlib.sha256(binary.read_bytes()).hexdigest(),'parent_binary_sha256':manifest['binary_sha256'],'link':link},indent=2)+'\n')
print(binary)
