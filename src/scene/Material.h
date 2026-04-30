#pragma once

#include "../core/Math.h"

namespace rt {

struct Isect;
class Scene;

class MaterialParameter {
public:
    MaterialParameter() : value_(0.0) {}
    MaterialParameter(const glm::dvec3& v) : value_(v) {}
    MaterialParameter(double v) : value_(v) {}

    glm::dvec3 value(const Isect&) const { return value_; }
    glm::dvec3 value() const { return value_; }

private:
    glm::dvec3 value_{0.0};
};

class Material {
public:
    void setAmbient(const MaterialParameter& m)      { ka_ = m; }
    void setDiffuse(const MaterialParameter& m)      { kd_ = m; }
    void setSpecular(const MaterialParameter& m)     { ks_ = m; }
    void setReflective(const MaterialParameter& m)   { kr_ = m; }
    void setTransmissive(const MaterialParameter& m) { kt_ = m; }
    void setEmissive(const MaterialParameter& m)     { ke_ = m; }
    void setShininess(double v) { shininess_ = v; }
    void setIndex(double v)     { index_ = v; }
    void setRoughness(double v) { roughness_ = v; }

    glm::dvec3 ambient(const Isect& i) const      { return ka_.value(i); }
    glm::dvec3 diffuse(const Isect& i) const      { return kd_.value(i); }
    glm::dvec3 specular(const Isect& i) const     { return ks_.value(i); }
    glm::dvec3 reflective(const Isect& i) const   { return kr_.value(i); }
    glm::dvec3 transmissive(const Isect& i) const { return kt_.value(i); }
    glm::dvec3 emissive(const Isect& i) const     { return ke_.value(i); }
    double shininess() const { return shininess_; }
    double index() const     { return index_; }
    double roughness() const { return roughness_; }

private:
    MaterialParameter ka_{glm::dvec3(0.1)};
    MaterialParameter kd_{glm::dvec3(0.7)};
    MaterialParameter ks_{glm::dvec3(0.0)};
    MaterialParameter kr_{glm::dvec3(0.0)};
    MaterialParameter kt_{glm::dvec3(0.0)};
    MaterialParameter ke_{glm::dvec3(0.0)};
    double shininess_ = 32.0;
    double index_ = 1.0;
    double roughness_ = 0.0;
};

}
