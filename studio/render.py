"""Noninteractive shot rendering with Cycles. Run via the installed Blender binary in background mode."""
import bpy,sys,time,warnings,os
from pathlib import Path
warnings.filterwarnings('ignore',category=DeprecationWarning)
path=Path(__file__).resolve().parent
sys.path.insert(0,str(path))
from bridge import Frame,ROOT
import surface
import argparse

def options():
    p=argparse.ArgumentParser()
    p.add_argument('--frame',type=float,default=2175.)
    p.add_argument('--width',type=int,default=960)
    p.add_argument('--samples',type=int,default=8)
    p.add_argument('--detail',type=int,default=1)
    p.add_argument('--save',action='store_true')
    p.add_argument('--output',default='work/cycles')
    p.add_argument('--study',default=0,type=int)
    p.add_argument('--orbit',type=float,default=0.)
    p.add_argument('--light',type=float,default=0.)
    return p.parse_args(sys.argv[sys.argv.index('--')+1:])
def cycles(args):
    sc=bpy.context.scene
    sc.render.engine='CYCLES'
    settings=bpy.context.preferences.addons['cycles'].preferences
    settings.compute_device_type='OPTIX'
    settings.refresh_devices()
    devices=[]
    for device in settings.devices:
        device.use=device.type=='OPTIX'
        if device.use:devices.append(device.name)
    if not devices:raise RuntimeError('No OptiX device selected')
    print('RENDER',devices,flush=True)
    sc.cycles.device='GPU'
    sc.cycles.use_denoising=True
    sc.cycles.denoiser='OPENIMAGEDENOISE'
    sc.cycles.denoising_use_gpu=True
    sc.cycles.use_adaptive_sampling=True
    sc.cycles.adaptive_threshold=.018
    sc.cycles.samples=args.samples
    sc.cycles.max_bounces=5
    sc.cycles.diffuse_bounces=2
    sc.cycles.glossy_bounces=3
    sc.cycles.transmission_bounces=3
    sc.cycles.sample_clamp_indirect=8.0
    sc.cycles.blur_glossy=.34
    sc.render.resolution_percentage=100
    sc.render.resolution_x=args.width
    sc.render.resolution_y=round(args.width*9/16)
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_depth='8' if args.width<1800 else '16'
    sc.render.image_settings.color_mode='RGB'
    sc.render.image_settings.compression=18
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    sc.view_settings.exposure=-.341
    sc.render.use_file_extension=True
    sc.render.use_persistent_data=True
    return sc
def main():
    args=options()
    if not bpy.app.background:raise RuntimeError('Headless only')
    t=time.perf_counter()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    f=Frame(args.frame,args.study,args.orbit,args.light)
    sc=cycles(args)
    surface.camera(f,args.width)
    surface.daylight(f)
    surface.geometry(f,args.detail)
    import lens
    lens.build(sc,f)
    out=ROOT/args.output
    out.parent.mkdir(parents=True,exist_ok=True)
    sc.render.filepath=str(out)+'.png'
    print('SETUP %.3f s'%(time.perf_counter()-t),flush=True)
    if args.save:
        sc.render.filepath='//Shot-'+str(int(f.frame))+'.png'
        bpy.ops.wm.save_as_mainfile(filepath=str(out)+'.blend',compress=True)
        sc.render.filepath=str(out)+'.png'
    bpy.ops.render.render(write_still=True)
    print('TOTAL %.3f s'%(time.perf_counter()-t),flush=True)
if __name__=='__main__':main()
