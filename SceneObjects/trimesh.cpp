#include "trimesh.h"
#include <algorithm>
#include <assert.h>
#include <cmath>
#include <float.h>
#include <string.h>
#include "../ui/TraceUI.h"
extern TraceUI *traceUI;
extern TraceUI *traceUI;

using namespace std;

Trimesh::~Trimesh() {
  for (auto f : faces)
    delete f;
}

// must add vertices, normals, and materials IN ORDER
void Trimesh::addVertex(const glm::dvec3 &v) { vertices.emplace_back(v); }

void Trimesh::addNormal(const glm::dvec3 &n) { normals.emplace_back(n); }

void Trimesh::addColor(const glm::dvec3 &c) { vertColors.emplace_back(c); }

void Trimesh::addUV(const glm::dvec2 &uv) { uvCoords.emplace_back(uv); }

// Returns false if the vertices a,b,c don't all exist
bool Trimesh::addFace(int a, int b, int c) {
  int vcnt = vertices.size();

  if (a >= vcnt || b >= vcnt || c >= vcnt)
    return false;

  TrimeshFace *newFace = new TrimeshFace(this, a, b, c);
  if (!newFace->degen)
    faces.push_back(newFace);
  else
    delete newFace;

  // Don't add faces to the scene's object list so we can cull by bounding
  // box
  return true;
}

// Check to make sure that if we have per-vertex materials or normals
// they are the right number.
const char *Trimesh::doubleCheck() {
  if (!vertColors.empty() && vertColors.size() != vertices.size())
    return "Bad Trimesh: Wrong number of vertex colors.";
  if (!uvCoords.empty() && uvCoords.size() != vertices.size())
    return "Bad Trimesh: Wrong number of UV coordinates.";
  if (!normals.empty() && normals.size() != vertices.size())
    return "Bad Trimesh: Wrong number of normals.";

  if (traceUI && traceUI->kdSwitch() && !faces.empty()) {
    ComputeLocalBoundingBox();
    kdtree.reset(KdTree<TrimeshFace>::build(
        faces, localBounds, 0, traceUI->getLeafSize()));
    fprintf(stderr, "[KD] built tree for mesh with %zu faces\n", faces.size());
  }

  return 0;
}

static long long g_faceChecks = 0;
static long long g_rays = 0;

bool Trimesh::intersectLocal(ray &r, isect &i) const {
  ++g_rays;
  if (kdtree) {
    double tmin, tmax;
    if (!localBounds.intersect(r, tmin, tmax)) return false;
    tmin = std::max(tmin, RAY_EPSILON);
    return kdtree->intersect(r, i, tmin, tmax);
  }

  // Linear scan fallback (no KD-tree)
  bool have_one = false;
  for (auto face : faces) {
    ++g_faceChecks;
    isect cur;
    if (face->intersectLocal(r, cur)) {
      if (!have_one || (cur.getT() < i.getT())) {
        i = cur;
        have_one = true;
      }
    }
  }
  if (!have_one)
    i.setT(1000.0);
  return have_one;
}

// Called at program end via atexit to print stats
static void printFaceStats() {
  if (g_rays > 0)
    fprintf(stderr, "[STATS] rays=%lld faceChecks=%lld avg=%.1f/ray\n",
            g_rays, g_faceChecks, (double)g_faceChecks / g_rays);
}
static int _reg = (atexit(printFaceStats), 0);

bool TrimeshFace::intersect(ray &r, isect &i) const {
  return intersectLocal(r, i);
}


// Intersect ray r with the triangle abc.  If it hits returns true,
// and put the parameter in t and the barycentric coordinates of the
// intersection in u (alpha) and v (beta).
bool TrimeshFace::intersectLocal(ray &r, isect &i) const {
  // YOUR CODE HERE
  //
  // FIXME: Add ray-trimesh intersection

  /* To determine the color of an intersection, use the following rules:
     - If the parent mesh has non-empty `uvCoords`, barycentrically interpolate
       the UV coordinates of the three vertices of the face, then assign it to
       the intersection using i.setUVCoordinates().
     - Otherwise, if the parent mesh has non-empty `vertexColors`,
       barycentrically interpolate the colors from the three vertices of the
       face. Create a new material by copying the parent's material, set the
       diffuse color of this material to the interpolated color, and then 
       assign this material to the intersection.
     - If neither is true, assign the parent's material to the intersection.
  */
  glm::dvec3 P = r.getPosition();
  glm::dvec3 D = r.getDirection();

  glm::dvec3 A = parent->vertices[ids[0]];
  glm::dvec3 B = parent->vertices[ids[1]];
  glm::dvec3 C = parent->vertices[ids[2]];

  glm::dvec3 BminusA = B - A;
  glm::dvec3 CminusA = C - A;

  glm::dvec3 DcrossCminusA = glm::cross(D, CminusA);
  double determinant = glm::dot(BminusA, DcrossCminusA);

  if (0 <= determinant && determinant < RAY_EPSILON) {
    return false;
  }

  glm::dvec3 PminusA = P - A;
  double b = glm::dot(PminusA, DcrossCminusA) / determinant;
  if (!(0 <= b && b <= 1.0)) {
    return false;
  }

  glm::dvec3 PAcrossBA = glm::cross(PminusA, BminusA);
  double c = glm::dot(D, PAcrossBA) / determinant;
  if (!(0 <= c && b + c <= 1.0)) {
    return false;
  }

  double t = glm::dot(CminusA, PAcrossBA) / determinant;
  // not sure what value to use just know if t is small we return
  if (t <= RAY_EPSILON) {
    return false;
  }

  double a = 1.0 - b - c;
  // Set intersection parameters
  i.setT(t);
  i.setObject(parent);
  i.setBary(a, b, c);
  // interpolate from vertex normal or trimesh face normal
  if (parent->vertNorms && !parent->normals.empty()) {
    glm::dvec3 n = a * parent->normals[ids[0]] +
                    b  * parent->normals[ids[1]] +
                    c * parent->normals[ids[2]];
    i.setN(glm::normalize(n));
  } else {
    i.setN(normal);
  }

  Material m = parent->getMaterial();

  // Determine the color / material of the intersection
  if (!parent->uvCoords.empty()) {
    // use uv coords
    glm::dvec2 coordinates = a * parent->uvCoords[ids[0]] +
                     b  * parent->uvCoords[ids[1]] +
                     c * parent->uvCoords[ids[2]];
    i.setUVCoordinates(coordinates);
    i.setMaterial(m);
  } else if (!parent->vertColors.empty()) {
    // use vertex colors
    glm::dvec3 color = a * parent->vertColors[ids[0]] +
                         b  * parent->vertColors[ids[1]] +
                        c * parent->vertColors[ids[2]];
    m.setDiffuse(color);
    i.setMaterial(m);
  } else {
    i.setMaterial(parent->getMaterial());
  }

  return true;
}

// Once all the verts and faces are loaded, per vertex normals can be
// generated by averaging the normals of the neighboring faces.
void Trimesh::generateNormals() {
  int cnt = vertices.size();
  normals.resize(cnt);
  std::vector<int> numFaces(cnt, 0);

  for (auto face : faces) {
    glm::dvec3 faceNormal = face->getNormal();

    for (int i = 0; i < 3; ++i) {
      normals[(*face)[i]] += faceNormal;
      ++numFaces[(*face)[i]];
    }
  }

  for (int i = 0; i < cnt; ++i) {
    if (numFaces[i])
      normals[i] /= numFaces[i];
  }

  vertNorms = true;
}

