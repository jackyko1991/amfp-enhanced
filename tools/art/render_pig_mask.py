# Blender (headless) render of the game's pig mask model for the AMFP Enhanced banner (tools/art/README.md).
#   Blender -b --python render_pig_mask.py -- <dir> <out.png> [samples]
import math
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
D, OUT = argv[0], argv[1]
SAMPLES = int(argv[2]) if len(argv) > 2 else 96

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene

# ---------------------------------------------------------------- the mask
bpy.ops.wm.obj_import(filepath=f"{D}/pig_mask.obj", forward_axis="NEGATIVE_Z", up_axis="Y")
meshes = [o for o in scene.objects if o.type == "MESH"]
for o in scene.objects:
    if o.type != "MESH":
        bpy.data.objects.remove(o, do_unlink=True)
bpy.ops.object.select_all(action="DESELECT")
for o in meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
if len(meshes) > 1:
    bpy.ops.object.join()
mask = bpy.context.view_layer.objects.active
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
# normalise: 1 unit across, resting on the floor (z = 0), centred
bb = [mask.matrix_world @ Vector(c) for c in mask.bound_box]
mn = Vector((min(v.x for v in bb), min(v.y for v in bb), min(v.z for v in bb)))
mx = Vector((max(v.x for v in bb), max(v.y for v in bb), max(v.z for v in bb)))
size = max(mx - mn)
mask.scale = (1.0 / size,) * 3
bpy.ops.object.transform_apply(scale=True)
bb = [mask.matrix_world @ Vector(c) for c in mask.bound_box]
mn = Vector((min(v.x for v in bb), min(v.y for v in bb), min(v.z for v in bb)))
mx = Vector((max(v.x for v in bb), max(v.y for v in bb), max(v.z for v in bb)))
mask.location -= Vector(((mn.x + mx.x) / 2, (mn.y + mx.y) / 2, mn.z))
bpy.ops.object.transform_apply(location=True)
bpy.ops.object.shade_smooth()
sub = mask.modifiers.new("smooth", "SUBSURF"); sub.levels = sub.render_levels = 1  # the game model is 520 triangles
print("MASK dims", tuple(round(d, 3) for d in mask.dimensions))

# material from the game's textures
mat = bpy.data.materials.new("pig_mask")
mat.use_nodes = True
nt = mat.node_tree
bsdf = nt.nodes["Principled BSDF"]
def tex(name, non_color=False):
    n = nt.nodes.new("ShaderNodeTexImage")
    n.image = bpy.data.images.load(f"{D}/{name}.png")
    if non_color:
        n.image.colorspace_settings.name = "Non-Color"
    return n
col = tex("pig_mask")
nt.links.new(col.outputs["Color"], bsdf.inputs["Base Color"])
nrm = tex("pig_mask_nrm", True)
nmap = nt.nodes.new("ShaderNodeNormalMap")
nmap.inputs["Strength"].default_value = 1.0
nt.links.new(nrm.outputs["Color"], nmap.inputs["Color"])
nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
spec = tex("pig_mask_spec", True)
sep = nt.nodes.new("ShaderNodeSeparateColor")
nt.links.new(spec.outputs["Color"], sep.inputs["Color"])
inv = nt.nodes.new("ShaderNodeMath")
inv.operation = "MULTIPLY_ADD"          # roughness = 0.75 - 0.55 * spec
inv.inputs[1].default_value = -0.55
inv.inputs[2].default_value = 0.75
nt.links.new(sep.outputs["Red"], inv.inputs[0])
nt.links.new(inv.outputs["Value"], bsdf.inputs["Roughness"])
bsdf.inputs["Coat Weight"].default_value = 0.25   # a glazed, painted-ceramic sheen
bsdf.inputs["Coat Roughness"].default_value = 0.15
mask.data.materials.clear()
mask.data.materials.append(mat)

# lie it down a little, three-quarter view
# face looks along -Y; turn it a little towards the camera (left) and tip it back as if propped up
mask.rotation_euler = (math.radians(-8), 0, math.radians(-22))
mask.location = (0.62, 0.0, 0.0)

# ---------------------------------------------------------------- dark wooden floor (procedural)
bpy.ops.mesh.primitive_plane_add(size=12, location=(0, 0, 0))
floor = bpy.context.active_object
fm = bpy.data.materials.new("floor")
fm.use_nodes = True
fn = fm.node_tree
fb = fn.nodes["Principled BSDF"]
coord = fn.nodes.new("ShaderNodeTexCoord")
mapping = fn.nodes.new("ShaderNodeMapping")
mapping.inputs["Scale"].default_value = (6.0, 0.6, 1.0)     # long boards, running away from the camera
fn.links.new(coord.outputs["Object"], mapping.inputs["Vector"])
wave = fn.nodes.new("ShaderNodeTexWave")
wave.wave_type = "BANDS"
wave.inputs["Scale"].default_value = 3.0
wave.inputs["Distortion"].default_value = 2.0
wave.inputs["Detail"].default_value = 4.0
fn.links.new(mapping.outputs["Vector"], wave.inputs["Vector"])
ramp = fn.nodes.new("ShaderNodeValToRGB")
ramp.color_ramp.elements[0].color = (0.018, 0.009, 0.005, 1)
ramp.color_ramp.elements[1].color = (0.045, 0.022, 0.011, 1)
fn.links.new(wave.outputs["Fac"], ramp.inputs["Fac"])
fn.links.new(ramp.outputs["Color"], fb.inputs["Base Color"])
fb.inputs["Roughness"].default_value = 0.72
floor.data.materials.append(fm)

# ---------------------------------------------------------------- lights
def light(kind, loc, energy, color, size=0.3, spot=None, target=(0.55, 0, 0.25)):
    data = bpy.data.lights.new(kind, kind)
    data.energy = energy
    data.color = color
    if kind in ("AREA",):
        data.size = size
    if kind == "SPOT":
        data.spot_size = math.radians(spot or 40)
        data.spot_blend = 0.6
        data.shadow_soft_size = size
    o = bpy.data.objects.new(kind, data)
    scene.collection.objects.link(o)
    o.location = loc
    d = Vector(target) - Vector(loc)
    o.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return o
light("SPOT", (-0.4, -1.6, 2.4), 300, (1.0, 0.74, 0.46), size=0.2, spot=19, target=(0.62, 0, 0.35))  # warm key, above left
light("AREA", (1.5, 1.4, 1.9), 90, (0.55, 0.68, 1.0), size=0.8, target=(0.62, 0, 0.35))            # cold rim from behind
light("AREA", (0.0, -2.4, 0.3), 12, (1.0, 0.5, 0.3), size=2.5, target=(0.62, 0, 0.3))               # faint warm fill

# world: near black
world = bpy.data.worlds.new("w")
scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.004, 0.003, 0.003, 1)

# ---------------------------------------------------------------- camera: banner framing
cam_data = bpy.data.cameras.new("cam")
cam_data.lens = 50
cam = bpy.data.objects.new("cam", cam_data)
scene.collection.objects.link(cam)
cam.location = (-1.0, -4.6, 1.05)
target = Vector((-0.3, 0.0, 0.36))
cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
cam_data.dof.use_dof = True
cam_data.dof.focus_distance = (Vector((0.62, -0.2, 0.3)) - cam.location).length
cam_data.dof.aperture_fstop = 2.8
scene.camera = cam

r = scene.render
r.engine = "CYCLES"
scene.cycles.samples = SAMPLES
scene.cycles.use_denoising = True
try:
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = "METAL"
    prefs.get_devices()
    for d in prefs.devices:
        d.use = True
    scene.cycles.device = "GPU"
    print("GPU devices:", [(d.name, d.type, d.use) for d in prefs.devices])
except Exception as e:  # CPU is fine too
    print("GPU setup:", e)
r.resolution_x, r.resolution_y = 2600, 744
r.resolution_percentage = 100
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Punchy"
r.image_settings.file_format = "PNG"
r.filepath = OUT
bpy.ops.render.render(write_still=True)
print("RENDERED", OUT)
