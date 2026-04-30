#include "JsonParser.h"

#include "../primitives/Box.h"
#include "../primitives/Cone.h"
#include "../primitives/Cylinder.h"
#include "../primitives/Sphere.h"
#include "../primitives/Square.h"
#include "../primitives/Trimesh.h"
#include "../scene/Camera.h"
#include "../scene/Light.h"
#include "../scene/Material.h"
#include "../scene/Scene.h"

#define TINYOBJLOADER_IMPLEMENTATION
#define TINYOBJLOADER_USE_DOUBLE
#include "tiny_obj_loader.h"

#include <json.hpp>

#include <filesystem>
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace nlohmann {
static void from_json(const json& j, glm::dvec3& v) {
    v.x = j.at(0).get<double>();
    v.y = j.at(1).get<double>();
    v.z = j.at(2).get<double>();
}
}

namespace rt {

namespace {

constexpr size_t MAX_RECOMMENDED_VERTS = 5'000'000;

struct ParseData {
    Scene* scene = nullptr;
    fs::path sceneDir;
    Material currentMaterial;
    std::vector<glm::dmat4> transformStack;

    glm::dmat4 currentTransform() const {
        glm::dmat4 m(1.0);
        for (const auto& t : transformStack) m = m * t;
        return m;
    }
};

bool hasKey(const json& j, const std::string& k) { return j.find(k) != j.end(); }

template <typename F>
void ignoreMissing(F&& f) {
    try { f(); } catch (const json::exception&) {}
}

MaterialParameter parseMaterialParameter(const json& j, ParseData&) {
    if (hasKey(j, "constant")) return MaterialParameter(j.at("constant").get<glm::dvec3>());
    if (hasKey(j, "mapped")) {
        throw ParserException("Texture mapping is not yet supported in this build");
    }
    throw ParserException("Material parameter must be 'constant' (textures not supported yet)");
}

Material parseMaterial(const json& j, ParseData& pd) {
    Material m = pd.currentMaterial;
    ignoreMissing([&]{ m.setAmbient     (parseMaterialParameter(j.at("ambient"),      pd)); });
    ignoreMissing([&]{ m.setDiffuse     (parseMaterialParameter(j.at("diffuse"),      pd)); });
    ignoreMissing([&]{ m.setSpecular    (parseMaterialParameter(j.at("specular"),     pd)); });
    ignoreMissing([&]{ m.setReflective  (parseMaterialParameter(j.at("reflective"),   pd)); });
    ignoreMissing([&]{ m.setTransmissive(parseMaterialParameter(j.at("transmissive"), pd)); });
    ignoreMissing([&]{ m.setEmissive    (parseMaterialParameter(j.at("emissive"),     pd)); });
    ignoreMissing([&]{ m.setShininess(j.at("shininess").get<double>()); });
    ignoreMissing([&]{ m.setIndex    (j.at("index").get<double>()); });
    ignoreMissing([&]{ m.setRoughness(j.at("roughness").get<double>()); });
    return m;
}

Material materialForGeometry(const json& j, ParseData& pd) {
    return hasKey(j, "material") ? parseMaterial(j.at("material"), pd) : pd.currentMaterial;
}

void parseCamera(const json& j, Camera& c) {
    ignoreMissing([&]{ c.setEye(j.at("position").get<glm::dvec3>()); });
    if (hasKey(j, "updir") || hasKey(j, "viewdir")) {
        glm::dvec3 viewdir = j.at("viewdir").get<glm::dvec3>();
        glm::dvec3 updir   = j.at("updir").get<glm::dvec3>();
        c.setLook(viewdir, updir);
    }
    ignoreMissing([&]{ c.setFOV(j.at("fov").get<double>()); });
    ignoreMissing([&]{ c.setAspectRatio(j.at("aspectRatio").get<double>()); });
    ignoreMissing([&]{ c.setAperture(j.at("aperture").get<double>()); });
    ignoreMissing([&]{ c.setFocalDist(j.at("focalDistance").get<double>()); });
}

DirectionalLight* parseDirectionalLight(const json& j) {
    return new DirectionalLight(
        j.at("direction").get<glm::dvec3>(),
        j.at("color").get<glm::dvec3>());
}

PointLight* parsePointLight(const json& j) {
    glm::dvec3 color = j.at("color").get<glm::dvec3>();
    glm::dvec3 pos   = j.at("position").get<glm::dvec3>();
    double k0 = 0.0, k1 = 0.0, k2 = 1.0;
    ignoreMissing([&]{ j.at("constant_attenuation_coeff").get_to(k0); });
    ignoreMissing([&]{ j.at("linear_attenuation_coeff").get_to(k1); });
    ignoreMissing([&]{ j.at("quadratic_attenuation_coeff").get_to(k2); });
    return new PointLight(pos, color, k0, k1, k2);
}

AreaLight* parseAreaLight(const json& j) {
    glm::dvec3 color  = j.at("color").get<glm::dvec3>();
    glm::dvec3 center = j.at("position").get<glm::dvec3>();
    glm::dvec3 uvec   = j.at("uvec").get<glm::dvec3>();
    glm::dvec3 vvec   = j.at("vvec").get<glm::dvec3>();
    int samples = 16;
    double k0 = 0.0, k1 = 0.0, k2 = 1.0;
    ignoreMissing([&]{ j.at("samples").get_to(samples); });
    ignoreMissing([&]{ j.at("constant_attenuation_coeff").get_to(k0); });
    ignoreMissing([&]{ j.at("linear_attenuation_coeff").get_to(k1); });
    ignoreMissing([&]{ j.at("quadratic_attenuation_coeff").get_to(k2); });
    return new AreaLight(center, uvec, vvec, color, samples, k0, k1, k2);
}

glm::dvec3 parseAmbientLight(const json& j) { return j.at("color").get<glm::dvec3>(); }

Geometry* parseSphere(const json& j, ParseData& pd) {
    auto* s = new Sphere();
    s->setMaterial(pd.scene->interMaterial(materialForGeometry(j, pd)));
    s->setTransform(pd.currentTransform());
    return s;
}
Geometry* parseBox(const json& j, ParseData& pd) {
    auto* b = new Box();
    b->setMaterial(pd.scene->interMaterial(materialForGeometry(j, pd)));
    b->setTransform(pd.currentTransform());
    return b;
}
Geometry* parseSquare(const json& j, ParseData& pd) {
    auto* s = new Square();
    s->setMaterial(pd.scene->interMaterial(materialForGeometry(j, pd)));
    s->setTransform(pd.currentTransform());
    return s;
}
Geometry* parseCylinder(const json& j, ParseData& pd) {
    auto* c = new Cylinder();
    c->setMaterial(pd.scene->interMaterial(materialForGeometry(j, pd)));
    c->setTransform(pd.currentTransform());
    ignoreMissing([&]{ c->setCapped(j.at("capped").get<bool>()); });
    return c;
}
Geometry* parseCone(const json& j, ParseData& pd) {
    double bottom = 1.0, top = 0.0, height = 1.0;
    bool capped = true;
    ignoreMissing([&]{ j.at("bottom_radius").get_to(bottom); });
    ignoreMissing([&]{ j.at("top_radius").get_to(top); });
    ignoreMissing([&]{ j.at("height").get_to(height); });
    ignoreMissing([&]{ j.at("capped").get_to(capped); });

    auto* c = new Cone(height, bottom, top, capped);
    c->setMaterial(pd.scene->interMaterial(materialForGeometry(j, pd)));
    c->setTransform(pd.currentTransform());
    return c;
}
Trimesh* parseTrimesh(const json& j, ParseData& pd) {
    auto* t = new Trimesh();
    t->setMaterial(pd.scene->interMaterial(materialForGeometry(j, pd)));
    t->setTransform(pd.currentTransform());

    glm::dvec3 pt;
    for (const json& pj : j.at("points")) { pj.get_to(pt); t->addVertex(pt); }

    std::vector<int> face;
    for (const json& fj : j.at("faces")) {
        fj.get_to(face);
        bool ok = false;
        if (face.size() == 3) {
            ok = t->addFace(face[0], face[1], face[2]);
        } else if (face.size() == 4) {
            ok  = t->addFace(face[0], face[1], face[2]);
            ok &= t->addFace(face[0], face[2], face[3]);
        } else {
            throw ParserException("Trimesh face must have 3 or 4 indices");
        }
        if (!ok) throw ParserException("Bad face: index out of range");
    }

    if (hasKey(j, "normals")) {
        glm::dvec3 n;
        for (const json& nj : j.at("normals")) { nj.get_to(n); t->addNormal(n); }
        t->setHasVertexNormals(true);
    }
    if (hasKey(j, "materials")) {
        throw ParserException("per-face 'materials' is not supported; use obj_mesh");
    }

    bool genNormals = false;
    ignoreMissing([&]{ j.at("gennormals").get_to(genNormals); });

    if (const char* err = t->validate()) throw ParserException(std::string("Trimesh: ") + err);
    if (genNormals) t->generateNormals();
    return t;
}

std::vector<Geometry*> parseObjMesh(const json& j, ParseData& pd) {
    std::string objFile = j.at("objfile").get<std::string>();
    fs::path path = pd.sceneDir / objFile;

    bool genNormals = false;
    ignoreMissing([&]{ j.at("gennormals").get_to(genNormals); });

    tinyobj::ObjReaderConfig cfg;
    cfg.mtl_search_path = pd.sceneDir.string();
    cfg.triangulate = true;
    cfg.vertex_color = false;

    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(path.string(), cfg)) {
        throw ParserException("Failed to parse OBJ: " + (reader.Error().empty() ? path.string() : reader.Error()));
    }
    if (!reader.Warning().empty()) std::cerr << "TinyObj: " << reader.Warning();

    const auto& attrib = reader.GetAttrib();
    const auto& shapes = reader.GetShapes();
    const auto& materials = reader.GetMaterials();

    if (attrib.vertices.size() / 3 > MAX_RECOMMENDED_VERTS) {
        std::cerr << "Warning: OBJ file has " << attrib.vertices.size() / 3
                  << " vertices; may run out of memory\n";
    }

    auto hash3 = [](uint64_t a, uint64_t b, uint64_t c) {
        auto h2 = [](uint64_t x, uint64_t y) { return ((x + y) * (x + y + 1) / 2) + y; };
        return h2(h2(a, b), c);
    };
    struct IdxHash { size_t operator()(const tinyobj::index_t& i) const {
        auto h2 = [](uint64_t a, uint64_t b) { return ((a + b) * (a + b + 1) / 2) + b; };
        return h2(h2(i.vertex_index, i.normal_index), i.texcoord_index);
    }};
    struct IdxEq { bool operator()(const tinyobj::index_t& a, const tinyobj::index_t& b) const {
        return a.vertex_index == b.vertex_index &&
               a.normal_index == b.normal_index &&
               a.texcoord_index == b.texcoord_index;
    }};
    (void)hash3;

    std::vector<Geometry*> results;

    for (const tinyobj::shape_t& s : shapes) {
        auto* t = new Trimesh();

        Material m = pd.currentMaterial;
        if (!materials.empty()) {
            const auto& mtl = materials[0];
            m.setAmbient     (MaterialParameter(glm::make_vec3(mtl.ambient)));
            m.setDiffuse     (MaterialParameter(glm::make_vec3(mtl.diffuse)));
            m.setSpecular    (MaterialParameter(glm::make_vec3(mtl.specular)));
            m.setEmissive    (MaterialParameter(glm::make_vec3(mtl.emission)));
            m.setTransmissive(MaterialParameter(glm::make_vec3(mtl.transmittance)));
            m.setShininess(mtl.shininess);
            m.setIndex(mtl.ior);
        }
        t->setMaterial(pd.scene->interMaterial(m));
        t->setTransform(pd.currentTransform());

        std::unordered_map<tinyobj::index_t, int, IdxHash, IdxEq> indexMap;
        auto getIdx = [&](tinyobj::index_t idx) {
            auto it = indexMap.find(idx);
            if (it != indexMap.end()) return it->second;
            int linear = static_cast<int>(indexMap.size());
            indexMap[idx] = linear;
            t->addVertex(glm::make_vec3(&attrib.vertices[3 * idx.vertex_index]));
            if (idx.normal_index != -1) {
                t->addNormal(glm::normalize(glm::make_vec3(&attrib.normals[3 * idx.normal_index])));
            }
            if (idx.texcoord_index != -1) {
                t->addUV(glm::make_vec2(&attrib.texcoords[2 * idx.texcoord_index]));
            }
            if (!attrib.colors.empty()) {
                t->addColor(glm::make_vec3(&attrib.colors[3 * idx.vertex_index]));
            }
            return linear;
        };

        for (size_t f = 0; f + 2 < s.mesh.indices.size(); f += 3) {
            int i0 = getIdx(s.mesh.indices[f]);
            int i1 = getIdx(s.mesh.indices[f + 1]);
            int i2 = getIdx(s.mesh.indices[f + 2]);
            t->addFace(i0, i1, i2);
        }

        if (!attrib.normals.empty()) t->setHasVertexNormals(true);
        if (genNormals) t->generateNormals();
        if (const char* err = t->validate()) throw ParserException(std::string("OBJ: ") + err);
        results.push_back(t);
    }
    return results;
}

std::vector<Geometry*> parseGeometry(const json& j, ParseData& pd) {
    if (j.size() != 1) throw ParserException("Geometry object must have exactly one key");
    auto it = j.begin();
    const std::string& key = it.key();
    const json& val = it.value();

    if (key == "sphere")   return { parseSphere(val, pd) };
    if (key == "box")      return { parseBox(val, pd) };
    if (key == "square")   return { parseSquare(val, pd) };
    if (key == "cylinder") return { parseCylinder(val, pd) };
    if (key == "cone")     return { parseCone(val, pd) };
    if (key == "tri_mesh") return { parseTrimesh(val, pd) };
    if (key == "obj_mesh") return parseObjMesh(val, pd);
    throw ParserException("Unknown geometry: " + key);
}

const std::string kTransformKeys[] = {"rotate", "scale", "translate", "transform"};
const std::string kGeomKeys[] = {"sphere","box","square","cylinder","cone","tri_mesh","obj_mesh"};

bool isTransformKey(const std::string& s) {
    for (const auto& k : kTransformKeys) if (s == k) return true;
    return false;
}
bool isGeometryKey(const std::string& s) {
    for (const auto& k : kGeomKeys) if (s == k) return true;
    return false;
}

std::vector<Geometry*> parseTransform(const json& j, ParseData& pd) {
    auto it = j.begin();
    const std::string& key = it.key();
    const json& val = it.value();

    glm::dmat4 xform(1.0);
    json children;
    if (key == "rotate") {
        glm::dvec3 axis = val.at(0).get<glm::dvec3>();
        double angle = val.at(1).get<double>();
        xform = glm::rotate(glm::dmat4(1.0), angle, axis);
        children = val.at(2);
    } else if (key == "scale") {
        glm::dvec3 s = val.at(0).get<glm::dvec3>();
        xform = glm::scale(glm::dmat4(1.0), s);
        children = val.at(1);
    } else if (key == "translate") {
        glm::dvec3 t = val.at(0).get<glm::dvec3>();
        xform = glm::translate(glm::dmat4(1.0), t);
        children = val.at(1);
    } else if (key == "transform") {
        std::vector<double> raw = val.at(0).get<std::vector<double>>();
        xform = glm::make_mat4(raw.data());
        children = val.at(1);
    } else {
        throw ParserException("Unknown transform: " + key);
    }

    pd.transformStack.push_back(xform);
    std::vector<Geometry*> geoms;
    for (const auto& child : children) {
        std::string childKey = child.begin().key();
        auto sub = isTransformKey(childKey) ? parseTransform(child, pd) : parseGeometry(child, pd);
        geoms.insert(geoms.end(), sub.begin(), sub.end());
    }
    pd.transformStack.pop_back();
    return geoms;
}

} // namespace

std::unique_ptr<Scene> JsonParser::parseFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw ParserException("Could not open scene file: " + path);
    std::stringstream ss; ss << in.rdbuf();
    fs::path p(path);
    return parseString(ss.str(), p.parent_path().string());
}

std::unique_ptr<Scene> JsonParser::parseString(const std::string& contents, const std::string& sceneDir) {
    json j = json::parse(contents);

    auto scene = std::make_unique<Scene>();
    ParseData pd;
    pd.scene = scene.get();
    pd.sceneDir = sceneDir;

    for (const auto& entry : j) {
        if (!entry.is_object() || entry.empty())
            throw ParserException("Each scene item must be a one-key object");
        std::string key = entry.begin().key();
        const json& val = entry.begin().value();

        if (key == "camera") {
            parseCamera(val, scene->camera());
        } else if (key == "material") {
            pd.currentMaterial = Material{};
            pd.currentMaterial = parseMaterial(val, pd);
        } else if (key == "ambient_light") {
            scene->setAmbient(parseAmbientLight(val));
        } else if (key == "directional_light") {
            scene->addLightRaw(parseDirectionalLight(val));
        } else if (key == "point_light") {
            scene->addLightRaw(parsePointLight(val));
        } else if (key == "area_light") {
            scene->addLightRaw(parseAreaLight(val));
        } else if (isTransformKey(key)) {
            for (auto* g : parseTransform(entry, pd)) scene->addGeometryRaw(g);
        } else if (isGeometryKey(key)) {
            for (auto* g : parseGeometry(entry, pd)) scene->addGeometryRaw(g);
        } else {
            throw ParserException("Unknown scene key: " + key);
        }
    }

    return scene;
}

} // namespace rt
