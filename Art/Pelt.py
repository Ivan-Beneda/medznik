"""Carve and fit one connected coat over a 19-joint chamois skeleton.

This program is an art tool. It runs in an empty Blender session via Chamois.py.
World/Wildlife.cpp poses the corresponding joints on the actual terrain.
"""
import math
from math import sqrt, radians
import struct
import bmesh
import bpy
import numpy as np
from mathutils import Quaternion, Vector
from MeshKit import write_mesh, write_new

pivot = Vector((.286, 0, .674))
skull = pivot + Vector((.251, 0, .275))
tilt = Quaternion((0, 1, 0), radians(14))
down = Vector((0, 0, -1))
spine = Vector((.685, 0, .728)).normalized()


def leg(leading, right):
    """Flat ground rest position, before stride and pitching about the ribcage."""
    sign = 1 if right else -1
    x, y, z = (.314, .079 * sign, .64) if leading else (-.317, .087 * sign, .671)
    hip = Vector((x, y, z))
    ankle = Vector((x + (.012 if leading else -.014), y, .071))
    bend = .034 if leading else -.041
    hock = ankle + Vector((bend, 0, sqrt(.197 ** 2 - bend ** 2)))
    offset = hock - hip
    length = offset.length
    first, second = (.213, .218) if leading else (.241, .258)
    along = (length ** 2 + first ** 2 - second ** 2) * .5 / length
    across = sqrt(first ** 2 - along ** 2) * (-1 if leading else 1)
    knee = hip + (offset * along + Vector((-offset.z, 0, offset.x)) * across) / length
    return (hip, knee, hock, ankle)


def fit(parts):
    """Transform the lofts into the same local space used by the rest skeleton."""
    vertices, faces = [], []

    def add(part, at=Vector(), axis=Quaternion()):
        start = len(vertices)
        vertices.extend(tuple(at + axis @ Vector(point)) for point in part.vertices)
        faces.extend(tuple(i + start for i in loop) for loop in part.faces)

    add(parts['Buck'])
    add(parts['Throat'], pivot)
    add(parts['Head'], skull, tilt)
    bones = [('Ribcage', -1, Vector()), ('Cervical', 0, pivot), ('Skull', 1, skull)]
    for limb, name in enumerate(('FL', 'FR', 'HL', 'HR')):
        fore = limb < 2
        joints = leg(fore, limb % 2)
        for j, region in enumerate(('Upper', 'Lower', 'Cannon', 'Foot')):
            bones.append((name + '_' + region, len(bones) - 1 if j else 0, joints[j]))
            if j < 3:
                part = region + ('Fore' if fore else 'Hind') if j < 2 else region
                add(parts[part], joints[j], down.rotation_difference(joints[j + 1] - joints[j]))
    return vertices, faces, bones


def carve(vertices, faces):
    """Weld overlaps volumetrically, then sculpt ridges on the reduction cage."""
    mesh = bpy.data.meshes.new('Rupicapra')
    mesh.from_pydata(vertices, [], faces)
    mesh.update(calc_edges=True)
    obj = bpy.data.objects.new('Winter coat', mesh)
    bpy.context.scene.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    mesh.remesh_voxel_size = .0046
    mesh.use_remesh_preserve_volume = True
    if bpy.ops.object.voxel_remesh() != {'FINISHED'}:
        raise RuntimeError('Empty fleece')
    mesh = obj.data
    model = bmesh.new()
    model.from_mesh(mesh)
    points = list(model.verts)
    for _ in range(7):
        bmesh.ops.smooth_vert(model, verts=points, factor=.514, use_axis_x=True, use_axis_y=True, use_axis_z=True)
    model.normal_update()
    model.to_mesh(mesh)
    model.free()
    # Protect the face against the softer treatment of the bulky winter coat.
    face = obj.vertex_groups.new(name='Muzzle')
    face.add([v.index for v in mesh.vertices if v.co.x > .505 and v.co.z > .744], 1, 'REPLACE')
    reduce = obj.modifiers.new('Fitted topology', 'DECIMATE')
    reduce.ratio = min(1., 28600 / max(1, len(mesh.polygons) * 2))
    reduce.use_collapse_triangulate = True
    reduce.vertex_group = face.name
    reduce.vertex_group_factor = 1.8
    reduce.invert_vertex_group = True
    result = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    reduced = result.to_mesh()
    reduced.calc_loop_triangles()
    xyz = np.asarray([v.co[:] for v in reduced.vertices], dtype=float)
    normal = np.asarray([v.normal[:] for v in reduced.vertices], dtype=float)
    triangles = np.asarray([t.vertices[:] for t in reduced.loop_triangles], dtype=np.int32)
    result.to_mesh_clear()
    # Verify a single closed connected shell before adding coarse hairs.
    adjacency = [[] for _ in xyz]
    counts = {}
    for a, b, c in triangles:
        for i, j in ((a, b), (b, c), (c, a)):
            adjacency[i].append(j)
            edge = min(i, j), max(i, j)
            counts[edge] = counts.get(edge, 0) + 1
    reached, stack = set(), [0]
    while stack:
        vertex = stack.pop()
        if vertex not in reached:
            reached.add(vertex)
            stack.extend(adjacency[vertex])
    if len(reached) != len(xyz) or set(counts.values()) != {2}:
        raise ValueError(f'Check profile connectivity {len(reached)}/{len(xyz)} {set(counts.values())}')
    if np.min(np.linalg.norm(normal, axis=-1)) < .88:
        raise ValueError('Degenerate normal')
    x, y, z = xyz.T
    sides = curve(abs(y), .083, .133)
    # Shoulder blades, haunches and the ridge of the winter coat at the neck.
    sculpt = np.exp(-((x - .314 + (z - .512) * .29) / .062) ** 2 - ((z - .601) / .15) ** 2) * .016
    sculpt += np.exp(-((x + .368 - (z - .551) * .63) / .112) ** 2 - ((z - .583) / .19) ** 2) * .018
    sculpt -= np.exp(-((x + .201 + (z - .607) * .25) / .045) ** 2 - ((z - .578) / .131) ** 2) * .012
    crest = np.exp(-(y / .026) ** 2 - ((x - .116) / .384) ** 4) * curve(z, .732, .791)
    fleck = np.sin(z * 172 - x * 59 + 1.65 * np.sin(y * 83)) * .0014 * curve(z, .301, .468) * curve(x, .51, .40)
    xyz += normal * (sides * sculpt + crest * .019 + fleck)[:, None]
    print('Connected fleece', len(xyz), len(triangles), flush=True)
    return xyz, triangles, normal


def curve(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def normalized(v):
    return v / np.maximum(1e-8, np.linalg.norm(v, axis=-1, keepdims=True))


def weigh(xyz, bones):
    """Blend soft volumes across joints without assigning legs to their neighbour."""
    x, y, z = xyz.T
    shoulder = (xyz - np.asarray(pivot)) @ np.asarray(spine)
    neck = curve(shoulder, -.063, .209) * curve(x, .141, .328)
    # Preserve the muzzle and eye sockets exactly when looking over a shoulder.
    jaw = curve(x + (z - .877) * .44, .413, .538) * curve(z, .687, .805)
    neck = np.maximum(neck, jaw)
    weights = np.zeros((len(x), len(bones)), dtype=float)
    weights[:, 0], weights[:, 1], weights[:, 2] = 1 - neck, neck - jaw, jaw
    for i in range(4):
        base = 3 + i * 4
        hip, knee, hock, foot = (np.asarray(v[2]) for v in bones[base:base + 4])
        sign_x, sign_y = (1 if i < 2 else -1), (1 if i % 2 else -1)
        flow = np.minimum(curve(x * sign_x, .054, .247), curve(z, hip[2] + .048, .459))
        flow = np.maximum(flow, curve(z, .519, .362) * curve(x * sign_x, .054, .177))
        flow *= curve(y * sign_y, -.004, .061 - .052 * curve(z, .414, .336))
        # The knee is not the lowest point on the rump. Fade along the
        # bisector of the bones, instead of using a horizontal plane.
        lower = curve((xyz - knee) @ normalized(hock - hip), -.078, .064)
        cannon = curve((xyz - hock) @ normalized(foot - knee), -.054, .069)
        hoof = curve(z, .117, .064)
        weights[:, :3] *= (1 - flow[:, None])
        weights[:, base] = flow * (1 - lower)
        weights[:, base + 1] = flow * lower * (1 - cannon)
        weights[:, base + 2] = flow * lower * cannon * (1 - hoof)
        weights[:, base + 3] = flow * lower * cannon * hoof
    weights = np.maximum(weights, 0)
    weights /= weights.sum(axis=-1, keepdims=True)
    if not np.all(np.isfinite(weights)) or min(weights.max(axis=0)) < .61:
        raise ValueError(f'Check skeleton, peaks per joint {weights.max(axis=0)}')
    return weights


def dye(xyz, normal, rng):
    """Dark chest and neck, cream throat and rump, an unbroken cheek stripe."""
    x, y, z = xyz.T
    darkness = np.array([.012, .008, .005])
    nut = np.array([.092, .058, .035])
    tawny = np.array([.159, .095, .041])
    ivory = np.array([.69, .557, .429])
    sand = np.array([.414, .307, .186])

    def mix(a, b, t):
        return a + (b - a) * t[:, None]

    lane = z + .009 * np.sin(12 * x - .6) + .0021 * np.sin(101 * x + 157 * y)
    flank = mix(nut, tawny, curve(lane, .408, .649))
    flank = mix(flank, darkness, curve(lane, .626, .793))
    flank = mix(flank, darkness, curve(abs(y), .081, .025) * curve(z, .733, .808))
    rump = curve(-x, .354, .491) * curve(z, .703, .642) * curve(z, .367, .538)
    belly = curve(z, .483, .413) * curve(abs(x), .26, .114)
    flank = mix(flank, sand, .78 * np.maximum(belly, rump))
    flank = mix(flank, darkness, np.maximum(curve(-x, .486, .54), curve(z, .513, .298)))
    flank = mix(flank, darkness, .82 * curve(x, .17, .306) * curve(lane, .767, .533))
    throat = (xyz - np.asarray(pivot)) @ np.asarray(spine)
    along = (xyz - np.asarray(pivot)) @ np.asarray(spine.cross(Vector((0, 1, 0))))
    collar = mix(nut * .68, darkness, curve(along, .012, .132))
    collar = mix(collar, darkness, curve(along, -.031, -.101))
    collar = mix(collar, sand, curve(throat, .138, .262) * curve(-along, .056, .116))
    flank = mix(flank, collar, curve(throat, -.115, .127))
    a, b, c = ((xyz - np.asarray(skull)) @ np.asarray(tilt.to_matrix())).T
    hat = curve(c, .058, .112) * curve(a, .151, -.049)
    cheek = mix(sand, ivory, curve(c, -.097, .019))
    cheek = mix(cheek, nut, hat * .73)
    stripe_z = .059 - .435 * a + .009 * np.sin(a * 31 + 1.33)
    width = .038 - .013 * curve(a, .065, .207)
    stripe = curve(abs(c - stripe_z), width * 1.16, width * .73) * curve(abs(b), .009, .036)
    cheek = mix(cheek, darkness * .7, np.maximum(stripe, curve(a, .209, .253)))
    colour = mix(flank, cheek, curve(a + .29 * c, -.067, .029) * curve(z, .719, .801))
    fleck = .132 * np.sin(x * 65 - z * 153 - 1.8 * np.cos(x * 51 - y * 73)) + rng.uniform(-.146, .146, len(x))
    value = np.clip(.799 + normal[:, 2] * .134 + fleck, .4, 1.3)
    return np.clip(colour * value[:, None], .003922, .99)


def bristles(body, normals, triangles, colours, weights, rng):
    """Angular, swept clusters along the mane, abdomen and shaggy upper limbs."""
    a, b, c = body[triangles].transpose(1, 0, 2)
    area = np.linalg.norm(np.cross(b - a, c - a), axis=-1)
    x, y, z = ((a + b + c) / 3).T
    mane = curve(z, .724, .802) * curve(abs(y), .063, 0)
    beard = curve(x, .298, .422) * curve(z, .774, .641)
    bias = (.33 + 1.78 * mane + .91 * beard) * curve(x, .542, .419) * curve(z, .261, .438)
    choose = area * bias
    count = 4270
    idx = rng.choice(len(triangles), size=count, p=choose / choose.sum())
    points = triangles[idx]
    bary = rng.exponential(size=(count, 3))
    bary /= bary.sum(axis=1, keepdims=True)

    def at(data):
        return np.sum(data[points] * bary[:, :, None], axis=1)

    base = at(body)
    normal = normalized(at(normals))
    ratio = np.maximum(mane[idx], beard[idx] * .8)
    lean = np.column_stack((-.61 - .46 * mane[idx], rng.uniform(-.24, .24, count), -.77 + mane[idx] * 1.75))
    growth = normalized(lean - normal * np.sum(normal * lean, axis=1)[:, None] + normal * (.36 + .414 * ratio[:, None]))
    cross = normalized(np.cross(growth, normal))
    extent = rng.uniform(.013, .029, (count, 1)) * (1 + ratio[:, None] * .81)
    width = rng.uniform(.0018, .0051, (count, 1))
    root = base - normal * .00156
    tip = base + growth * extent
    # Triangular sections taper to a common tip. Use combed base normals for
    # the whole tuft so coarse facets cannot glitter in grazing light.
    strands = np.concatenate((root - cross * width, root + cross * width,
                              root + normal * .002 + growth * extent * .144, tip))
    topology = np.array([[0, 1, 3], [1, 2, 3], [2, 0, 3]])
    indices = len(body) + np.concatenate([np.arange(count)[:, None] + row[None, :] * count for row in topology])
    base_colour = at(colours) * rng.uniform(.611, 1.212, (count, 1))
    colour = np.concatenate([base_colour, base_colour, base_colour, base_colour * 1.246])
    return (np.concatenate((body, strands)), np.concatenate((triangles, indices)),
            np.concatenate((normals, np.tile(normal, (4, 1)))), np.concatenate((colours, colour)),
            np.concatenate((weights, np.tile(at(weights), (4, 1)))))


def dress(folder, parts):
    vertices, faces, bones = fit(parts)
    body, tri, normals = carve(vertices, faces)
    rng = np.random.default_rng(19781102)
    colour = dye(body, normals, rng)
    weights = weigh(body, bones)
    xyz, tri, normals, colour, weights = bristles(body, normals, tri, colour, weights, rng)
    # Triplanar atlas per triangle, so the backs and bellies have non-singular
    # tangents too. Authored colour remains continuous across projection seams.
    a, b, c = xyz[tri].transpose(1, 0, 2)
    cross = np.cross(b - a, c - a)
    if np.min(np.linalg.norm(cross, axis=1)) < 1e-11:
        raise ValueError('Collapsed tuft')
    major = np.argmax(abs(cross), axis=1)
    first, second = (major + 1) % 3, (major + 2) % 3
    uv = np.stack((xyz[tri, first[:, None]], xyz[tri, second[:, None]]), axis=2) * 2.92
    rgba = np.column_stack((colour, np.ones(len(xyz))))
    write_mesh(folder, 'Chamois', xyz, tri, uv, normals, ['Fleece'], colors=rgba, distance_field=False)
    # Transient import stream only. Bind offsets are relative centimetres.
    packet = [struct.pack('<2I', len(xyz), len(bones))]
    for name, parent, joint in bones:
        offset = joint if parent < 0 else joint - bones[parent][2]
        packet.append(struct.pack('<20si3f', name.encode('ascii'), parent, *(offset * 100)))
    idx = np.argsort(-weights, axis=1, kind='stable')[:, :4]
    influence = np.take_along_axis(weights, idx, axis=1)
    influence /= influence.sum(axis=1, keepdims=True)
    if not np.allclose(influence.sum(axis=1), 1.) or max(abs(weights.sum(axis=1) - 1.)) > 1e-6:
        raise ValueError('Weights')
    packet.extend([idx.astype('u1').tobytes(), influence.astype('<f4').tobytes()])
    digest = write_new(folder / 'Chamois.skin', b''.join(packet))
    print(len(bones), 'joints and four influences per vertex', digest[:14], flush=True)
