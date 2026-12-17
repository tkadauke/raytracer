#include "world/import/AdditiveManufacturingSceneImporter.h"

#include "core/formats/stl/StlFile.h"
#include "core/formats/threemf/ThreeMfPackage.h"
#include "core/geometry/Mesh.h"
#include "render/materials/MatteMaterial.h"
#include "render/primitives/MeshPrimitive.h"
#include "render/textures/ConstantColorTexture.h"
#include "world/import/ImportedSceneDefaults.h"
#include "world/import/SceneImporterRegistry.h"
#include "world/objects/CompiledPrimitive.h"
#include "world/objects/Group.h"
#include "world/objects/Scene.h"

#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QXmlStreamReader>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
  struct MeshDocument {
    Mesh mesh;
    QString formatName;
    QJsonObject properties;
  };

  QByteArray readFile(const QString& filename) {
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
      throw std::runtime_error("unable to read additive manufacturing source");
    }
    return file.readAll();
  }

  double attributeDouble(const QXmlStreamAttributes& attributes, const QString& name) {
    bool ok = false;
    const double value = attributes.value(name).toDouble(&ok);
    if (!ok) {
      throw std::runtime_error("3MF vertex attribute is not numeric");
    }
    return value;
  }

  int attributeInt(const QXmlStreamAttributes& attributes, const QString& name) {
    bool ok = false;
    const int value = attributes.value(name).toInt(&ok);
    if (!ok) {
      throw std::runtime_error("3MF triangle index attribute is not numeric");
    }
    return value;
  }

  Mesh parse3MfModelXml(const QByteArray& xml) {
    QXmlStreamReader reader(xml);
    std::vector<Vector3d> vertices;
    Mesh mesh;

    while (!reader.atEnd()) {
      reader.readNext();
      if (!reader.isStartElement())
        continue;

      const QStringView name = reader.name();
      const auto attributes = reader.attributes();
      if (name == QStringLiteral("vertex")) {
        vertices.emplace_back(attributeDouble(attributes, QStringLiteral("x")),
                              attributeDouble(attributes, QStringLiteral("y")),
                              attributeDouble(attributes, QStringLiteral("z")));
      } else if (name == QStringLiteral("triangle")) {
        const int v1 = attributeInt(attributes, QStringLiteral("v1"));
        const int v2 = attributeInt(attributes, QStringLiteral("v2"));
        const int v3 = attributeInt(attributes, QStringLiteral("v3"));
        if (v1 < 0 || v2 < 0 || v3 < 0 || v1 >= static_cast<int>(vertices.size()) ||
            v2 >= static_cast<int>(vertices.size()) || v3 >= static_cast<int>(vertices.size())) {
          throw std::runtime_error("3MF triangle references a missing vertex");
        }
        mesh.addTriangle(vertices[v1], vertices[v2], vertices[v3]);
      }
    }

    if (reader.hasError()) {
      throw std::runtime_error(reader.errorString().toStdString());
    }
    if (mesh.faces().empty()) {
      throw std::runtime_error("3MF model did not contain any triangles");
    }
    return mesh;
  }

  MeshDocument parse3Mf(const QString& filename, const QByteArray& bytes) {
    QByteArray xml = bytes;
    if (bytes.startsWith("PK\003\004")) {
      const auto package = core::threemf::ThreeMfPackage::read(filename);
      xml = package.part(package.modelPartName());
    }

    MeshDocument document;
    document.mesh = parse3MfModelXml(xml);
    document.formatName = QStringLiteral("3MF model");
    document.properties = QJsonObject{{"sourceFormat", "3mf"}};
    return document;
  }

  MeshDocument parseStl(const QByteArray& bytes) {
    std::istringstream input(std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    MeshDocument document;
    const core::formats::stl::StlFile file(input, document.mesh);
    if (document.mesh.faces().empty()) {
      if (file.encoding() == core::formats::stl::StlEncoding::Ascii)
        throw std::runtime_error("ASCII STL did not contain any facets");
      throw std::runtime_error("binary STL did not contain any triangles");
    }
    document.formatName = QStringLiteral("STL mesh");
    document.properties = QJsonObject{{"sourceFormat", "stl"}};
    return document;
  }

  void addDefaultView(Scene& scene, const Mesh& mesh) {
    // Order matches world::BoundsFramedViewSpec's member declaration order:
    // fallbackSize, minDistanceFloor, distanceMultiplier, positionDirection,
    // zoom, cameraId, cameraName, lightId, lightName, lightDirection.
    world::addBoundsFramedCameraAndLight(
      scene, mesh.bounds(),
      world::BoundsFramedViewSpec{
        Vector3d(1.0, 1.0, 1.0), 1.0, 3.0, Vector3d(0.0, -1.0, 0.65), 1.2,
        QStringLiteral("additive-camera"), QStringLiteral("Additive Manufacturing Camera"),
        QStringLiteral("additive-light"), QStringLiteral("Additive Manufacturing Light"),
        Vector3d(-0.4, -0.6, -1.0),
      });
  }

  std::shared_ptr<render::Primitive> primitiveFor(Mesh mesh) {
    auto material = std::make_shared<render::MatteMaterial>(
      std::make_shared<render::ConstantColorTexture>(Colord(0.86, 0.68, 0.36)));
    material->setAmbientCoefficient(0.65);
    material->setDiffuseCoefficient(0.8);

    auto primitive = std::make_shared<render::MeshPrimitive>(
      std::move(mesh), render::MeshPrimitive::NormalMode::Flat);
    primitive->setMaterial(std::move(material));
    return primitive;
  }

  MeshDocument parseDocument(const QString& filename, const QByteArray& bytes) {
    const QString extension = QFileInfo(filename).suffix().toLower();
    if (extension == QStringLiteral("stl"))
      return parseStl(bytes);
    if (extension == QStringLiteral("3mf"))
      return parse3Mf(filename, bytes);
    throw std::runtime_error("unsupported additive manufacturing extension");
  }
}

namespace world {

  QString AdditiveManufacturingSceneImporter::name() const {
    return QStringLiteral("additive");
  }

  QStringList AdditiveManufacturingSceneImporter::supportedExtensions() const {
    return {QStringLiteral("stl"), QStringLiteral("3mf")};
  }

  ImportOptionSchemas AdditiveManufacturingSceneImporter::optionSchema() const {
    return {};
  }

  ImportResult AdditiveManufacturingSceneImporter::importFile(const QString& filename,
                                                              const ImportOptions&) const {
    ImportSourceMetadata source;
    source.importerName = name();
    source.sourcePath = filename;

    try {
      MeshDocument document = parseDocument(filename, readFile(filename));
      source.formatName = document.formatName;
      source.properties = document.properties;

      auto scene = std::make_unique<Scene>();
      scene->setName(QFileInfo(filename).baseName());
      scene->setAmbient(Colord(0.25, 0.25, 0.25));
      scene->setBackground(Colord(0.08, 0.1, 0.12));
      addDefaultView(*scene, document.mesh);

      auto root = std::make_unique<Group>();
      root->setName(QStringLiteral("Additive Manufacturing Model"));
      root->setMetadata(document.properties);
      root->setMetadataValue("sourcePath", filename);

      auto surface = std::make_unique<CompiledPrimitive>(primitiveFor(std::move(document.mesh)));
      surface->setName(QStringLiteral("Mesh body"));
      surface->setMetadata(document.properties);
      root->addChild(std::move(surface));

      scene->addChild(std::move(root));
      return ImportResult(std::move(scene), source);
    } catch (const std::exception& error) {
      return ImportResult::failed(
        {ImportDiagnostic::error(
          QString("Unable to import additive manufacturing source: %1").arg(error.what()),
          filename)},
        source);
    }
  }

}

static bool additiveManufacturingImporterRegistered =
  world::SceneImporterRegistry::self().registerClass<world::AdditiveManufacturingSceneImporter>(
    "additive");
