"""Convert the game's pig mask model (a Collada .DAE with one <triangles> mesh) to .obj for
Blender 5, which has no Collada importer. Reads the player's own game files; nothing from the
game is stored in this repository.

    python tools/art/dae_to_obj.py "<game>/entities/.../pig_mask.DAE" pig_mask.obj
"""
import re
import sys


def convert(dae_path: str, obj_path: str) -> None:
    s = open(dae_path, encoding="utf-8").read()

    def floats(suffix: str) -> list[float]:
        m = re.search(r'<float_array id="[^"]*%s"[^>]*>([^<]*)<' % re.escape(suffix), s)
        return [float(x) for x in m.group(1).split()]

    pos, nrm, uv = floats("-positions-array"), floats("-normals-array"), floats("-UVSet0-array")
    idx = [int(x) for x in re.search(r"<triangles[^>]*>.*?<p>([^<]*)</p>", s, re.S).group(1).split()]
    with open(obj_path, "w") as f:
        for i in range(0, len(pos), 3):
            f.write("v %f %f %f\n" % tuple(pos[i:i + 3]))
        for i in range(0, len(uv), 2):
            f.write("vt %f %f\n" % tuple(uv[i:i + 2]))
        for i in range(0, len(nrm), 3):
            f.write("vn %f %f %f\n" % tuple(nrm[i:i + 3]))
        for t in range(0, len(idx), 9):  # inputs: VERTEX 0, NORMAL 1, TEXCOORD 2
            f.write("f " + " ".join("%d/%d/%d" % (idx[t + k * 3] + 1, idx[t + k * 3 + 2] + 1, idx[t + k * 3 + 1] + 1)
                                    for k in range(3)) + "\n")


if __name__ == "__main__":
    convert(sys.argv[1], sys.argv[2])
