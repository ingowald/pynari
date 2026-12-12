import matplotlib.pyplot as plt
import numpy as np
import sys, getopt
import PIL.Image

#from pynari import *
import pynari as anari

width = 1024
height = 768

cam_pos = [0.0, 0.0, 0.0]
cam_up = [0.0, 1.0, 0.0]
cam_view = [0.1, 0.0, 1.0]

vertex = np.array([
  -1.0, -1.0, 3.0,
  -1.0,  1.0, 3.0,
   1.0, -1.0, 3.0,
   0.1,  0.1, 0.3
], dtype = np.float32)

color =  np.array([
  0.9, 0.5, 0.5, 1.0,
  0.8, 0.8, 0.8, 1.0,
  0.8, 0.8, 0.8, 1.0,
  0.5, 0.9, 0.5, 1.0
], dtype = np.float32)

index = np.array([
  0, 1, 2,
  1, 2, 3
], dtype = np.uint32)

print('@pynari: -------------------------------------------------------')
print('@pynari: running sample01 - the original ANARI "first light" ')
print('@pynari: sample that just renders a simple pair of triangles')
print('@pynari: -------------------------------------------------------')
device = anari.newDevice('default')

camera = device.newCamera('perspective')
camera.setParameter('aspect', anari.FLOAT32, width/height)
camera.setParameter('position',anari.FLOAT32_VEC3, cam_pos)
camera.setParameter('direction',anari.float3,cam_view)
camera.setParameter('up',anari.float3,cam_up)
camera.commitParameters()

world = device.newWorld()

mesh = device.newGeometry('triangle')

array = device.newArray1D(anari.FLOAT32_VEC3,vertex)
mesh.setParameter('vertex.position', anari.ARRAY1D, array)

array = device.newArray1D(anari.FLOAT32_VEC4, color)
mesh.setParameter('vertex.color', anari.ARRAY1D, array)

array = device.newArray1D(anari.UINT32_VEC3 , index)
mesh.setParameter('primitive.index', anari.ARRAY1D, array)
mesh.commitParameters()

material = device.newMaterial('matte')
# use the geometry's 'vertex.color'
material.setParameter('color', anari.STRING, 'color')
material.commitParameters()

surface = device.newSurface()
surface.setParameter('geometry', anari.GEOMETRY, mesh)
surface.setParameter('material', anari.MATERIAL, material)
surface.commitParameters()

world.setParameterArray1D('surface', anari.SURFACE, [ surface ])

light = device.newLight('directional')
light.setParameter('direction', anari.float3, (0,0,1))
light.setParameter('irradiance', anari.float, 1)
light.commitParameters()

array = device.newArray1D(anari.LIGHT, [light])
world.setParameter('light', anari.ARRAY1D, array)

world.commitParameters()


# background gradient: use an image of 1 pixel wide and 2 pixels high
bg_values = np.array(((.9,.9,.9,1.),(.15,.25,.8,1.)), dtype=np.float32).reshape((2,1,4))
bg_gradient = device.newArray2D(anari.float4, bg_values)


renderer = device.newRenderer('default')
if anari.has_cuda_capable_gpu():
    renderer.setParameter('pixelSamples', anari.INT32, 128)
else:
    renderer.setParameter('pixelSamples', anari.INT32, 8)
renderer.setParameter('background', anari.ARRAY2D, bg_gradient)
renderer.setParameter('ambientRadiance',anari.FLOAT32, .3)
renderer.commitParameters()


frame = device.newFrame()

frame.setParameter('size', anari.uint2, [width, height])

frame.setParameter('channel.color', anari.DATA_TYPE, anari.UFIXED8_RGBA_SRGB)
frame.setParameter('renderer', anari.RENDERER, renderer)
frame.setParameter('camera', anari.CAMERA, camera)
frame.setParameter('world', anari.WORLD, world)
frame.commitParameters()

frame.render()
fb_color = frame.get('channel.color')

pixels = np.array(fb_color)

out_file_name = ''
args = sys.argv[1:]
opts, args = getopt.getopt(args,"ho:",["help","output="])
for opt,arg in opts:
    if opt in ('-h','--help'):
        print('sample01.py [-o outfile.jpg]')
        sys.exit(0)
    elif opt in ('-o','--output'):
        out_file_name = arg

if out_file_name == '':
    plt.imshow(pixels)
    plt.gca().invert_yaxis()
    plt.show()
else:
    im = PIL.Image.fromarray(pixels)
    im = im.transpose(PIL.Image.FLIP_TOP_BOTTOM)
    print(f'@pynari: done. saving to {out_file_name}')
    im.convert('RGB').save(out_file_name)




