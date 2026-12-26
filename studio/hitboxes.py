"""Save one posed mesh and its collision boxes as an inspectable Blender scene."""
import argparse
import csv
from itertools import combinations, product
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bridge import Frame
from surface import CONVERT, newmesh


def names(row):
    return row['part'], f"{row['actor']}.{row['part']}"


def rows(args):
    actors = ('hero', 'beast') if args.actor == 'both' else (args.actor,)
    with args.csv.open(newline='') as file:
        records = csv.DictReader(file)
        if not records.fieldnames or 'actor' not in records.fieldnames or 'id' not in records.fieldnames:
            raise ValueError('Expected a *-boxes.csv report')
        if 'index' in records.fieldnames and args.index is None:
            raise ValueError('Select --index 0 to 3 for a shutter report')
        if 'index' not in records.fieldnames and args.index is not None:
            raise ValueError('Use --index only with a shutter report')
        for row in records:
            if np.float32(row['frame']) != np.float32(args.frame):
                continue
            if args.index is not None and int(row.get('index', -1)) != args.index:
                continue
            if args.actor != 'scene' and row['actor'] not in actors:
                continue
            if not args.parts or any(name in args.parts for name in names(row)):
                yield row


def material(name, color):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    return mat


def wire(collection, row, origin, axes, half):
    name = f"{int(row['id']):04}  {row['part']}"
    curve = bpy.data.curves.new(name, 'CURVE')
    curve.dimensions = '3D'
    curve.bevel_depth = max(.012, min(.065, np.max(half) * .010))
    curve.bevel_resolution = 1
    corners = np.array(list(product((-1, 1), repeat=3))) * half
    for i, j in combinations(range(8), 2):
        if (i ^ j) in (1, 2, 4):
            segment = curve.splines.new('POLY')
            segment.points.add(1)
            segment.points[0].co = (*corners[i], 1.)
            segment.points[1].co = (*corners[j], 1.)
    part = row['part']
    color = (.03, .94, .73)
    if part in ('pelvis', 'belly') or 'elbow' in part:
        color = (1., .67, .065)
    elif 'upper_arm' in part or 'knee' in part:
        color = (.55, .88, .07)
    elif 'claw' in part or 'shin' in part or 'foot' in part:
        color = (.13, .59, 1.)
    elif row['actor'] == 'beast':
        color = (.68, .52, 1.)
    elif row['actor'] in ('building', 'street'):
        color = (1., .55, .18)
    if int(row['pairs']):
        color = (1., .04, .09)
    curve.materials.append(material('Wire ' + str(color), color))
    obj = bpy.data.objects.new(name, curve)
    collection.objects.link(obj)
    obj.matrix_world = Matrix((axes @ CONVERT).T.tolist()).to_4x4()
    obj.location = origin @ CONVERT
    obj.show_in_front = True
    for field in ('id', 'shape', 'instance', 'first', 'triangles', 'pairs'):
        obj[field] = int(row[field])
    obj['actor'] = row['actor']
    obj['part'] = part
    obj['half_extents'] = half.tolist()
    return (corners @ axes + origin) @ CONVERT


def inspect(args):
    records = list(rows(args))
    if not records:
        raise ValueError('No matching boxes')
    missing = set(args.parts or ()) - {name for r in records for name in names(r)}
    if missing:
        raise ValueError('Unknown parts for the selected actor and frame: ' + ', '.join(sorted(missing)))
    if args.actor == 'both' and len({r['actor'] for r in records}) != 2:
        raise ValueError('Select parts from both actors')
    scene = bpy.context.scene
    frame = float(records[0].get('time', args.frame))
    scene.render.fps = 24
    scene.frame_start = scene.frame_end = int(frame)
    scene.frame_set(int(frame), subframe=frame - int(frame))
    data = Frame(frame)
    by_shape = {}
    for draw in data.obj:
        by_shape.setdefault(draw.kind, []).append(draw)
    boxes = bpy.data.collections.new(f'Boxes | {args.actor} | {frame:.9g}')
    scene.collection.children.link(boxes)
    geometry, groups, bounds = {}, {}, []
    # A shot-wide road should not zoom the viewport out past the actors.
    road_only = all(r['part'] == 'road' for r in records)
    for row in records:
        actor, part = row['actor'], row['part']
        if (actor, part) not in groups:
            group = bpy.data.collections.new(f'{actor} | {part}')
            boxes.children.link(group)
            groups[actor, part] = group
        key = shape, instance = int(row['shape']), int(row['instance'])
        draw = by_shape[shape][instance]
        if key not in geometry:
            points, faces, _ = data.geometry(draw)
            geometry[key] = points, faces
            color = {'beast': (.49, .36, .31), 'hero': (.29, .37, .49)}.get(actor, (.2, .24, .3))
            newmesh(f'{actor} | {shape}.{instance} | {draw.name}', material(actor, color), points, faces)
        points, faces = geometry[key]
        first = int(row['first']) - draw.first
        end = first // 3 + int(row['triangles'])
        if first < 0 or first % 3 or end <= first // 3 or end > len(faces):
            raise ValueError('Box references an invalid mesh range')
        origin, x, y, z, half = [np.array([float(row[a+b]) for b in 'xyz']) for a in 'cxyzh']
        axes = np.stack([x, y, z])
        if (not np.isfinite([origin, x, y, z, half]).all() or np.any(half <= 0)
                or not np.allclose(axes @ axes.T, np.eye(3), atol=1.e-5) or np.linalg.det(axes) <= 0):
            raise ValueError(f"Invalid box {row['id']}")
        local = (points[np.unique(faces[first // 3:end])] - origin) @ axes.T
        if np.any(np.abs(local) > half + 2.e-4):
            raise ValueError(f"Stale box {row['id']}. Rebuild the bridge and regenerate the CSV.")
        corners = wire(groups[actor, part], row, origin, axes, half)
        if part != 'road' or road_only:
            bounds.append(corners)
    corners = np.concatenate(bounds)
    lo, hi = corners.min(axis=0), corners.max(axis=0)
    center = Vector((lo + hi) * .5)
    for area in bpy.context.screen.areas:
        if area.type == 'VIEW_3D':
            view = area.spaces.active
            view.shading.color_type = 'MATERIAL'
            view.overlay.show_overlays = False
            region = view.region_3d
            region.view_perspective = 'ORTHO'
            region.view_location = center
            region.view_distance = float(max(hi - lo)) * 1.25
            direction = {'oblique': (-.33, 1, -.16), 'top': (0, 0, -1), 'side': (-1, 0, 0)}
            region.view_rotation = Vector(direction[args.view]).to_track_quat('-Z', 'Y')
    scene['sample_time'] = frame
    scene['box_count'] = len(records)
    scene['actor'] = args.actor
    print(f'Checked {len(records)} boxes against {len(geometry)} mesh instances at {frame}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv', type=Path)
    parser.add_argument('frame', type=float)
    parser.add_argument('output', type=Path)
    parser.add_argument('--actor', choices=('hero', 'beast', 'both', 'building', 'street', 'scene'), default='hero')
    parser.add_argument('--view', choices=('oblique', 'top', 'side'), default='oblique')
    parser.add_argument('--parts', nargs='+')
    parser.add_argument('--index', type=int, choices=range(4))
    args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:])
    if not bpy.app.background:
        raise RuntimeError('Run in a separate Blender background process')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    inspect(args)
    bpy.ops.wm.save_as_mainfile(filepath=str(args.output.resolve()), compress=True)
