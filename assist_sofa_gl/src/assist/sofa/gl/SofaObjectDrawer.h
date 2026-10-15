#pragma once

#include <vector>
#include <unordered_map>
#include <memory>

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <assist/sofa/gl/SofaDisplayFlag.h>
#include <sofa/core/visual/VisualParams.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/core/visual/Shader.h>
#include <sofa/simulation/Node.h>
#include <sofa/component/visual/VisualModelImpl.h>

#include <sofa/gl/DrawToolGL.h>
#include <sofa/gl/Texture.h>
#include <sofa/helper/io/Image.h>
#include <sofa/core/objectmodel/DataFileName.h>


namespace assist::sofaplugin {

class SofaObjectDrawer
    : public gl::VisualModel<sofaplugin::AssistSofaObjectWrapper> {
public:

    typedef std::shared_ptr<SofaObjectDrawer> SPtr;

    SofaObjectDrawer(sofaplugin::AssistSofaObjectWrapper *o)
        : gl::VisualModel<sofaplugin::AssistSofaObjectWrapper>(o)
    {}

    void computeBBox(assist::gl::BoundingBox &bbox) override
    {
        getThis()->getSofa()->computeBBox(
            sofa::core::ExecParams::defaultInstance());

        const auto &bbox_sofa = getThis()->getSofa()->f_bbox.getValue();

        if (bbox_sofa.isValid()) {
            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
        }
    }

    std::string getClassName() const override
    {
        return m_object->getSofa()->getClassName();
    }

    void init(gl::VisualFlags *flag) override
    {
        flag->get<SofaDisplayFlag>();

        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::component::visual::VisualModelImpl *>(sofa)) {
            v->initVisual(sofa::core::visual::VisualParams::defaultInstance());
            v->updateBuffers();
        }
        else if (auto *v =
                 dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            // Needed for SurfaceXRayRenderer because it is a VisualModel
            // and not a VisualModelImpl.
            v->initVisual(sofa::core::visual::VisualParams::defaultInstance());
        }
    }

    void preDraw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {

            /*
             * Buffers only need to be updated during the normal rendering pass.
             * During the outline pass we still execute fwdDraw() because some
             * SOFA visual models use it to establish rendering state required
             * by drawVisual().
             */
            if (!flag->selectionMaskPass)
                v->updateVisual(flag->get<SofaDisplayFlag>()->getVParams());

            if (!dynamic_cast<sofa::core::visual::ShaderElement *>(sofa))
                v->fwdDraw(flag->get<SofaDisplayFlag>()->getVParams());
        }
    }

    void draw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            if (dynamic_cast<sofa::core::visual::ShaderElement *>(sofa) ||
                dynamic_cast<sofa::core::visual::Shader *>(sofa)) return;
            drawWithShaderElements(v, sofa, flag, false);
        }
        else {
            sofa->draw(flag->get<SofaDisplayFlag>()->getVParams());
        }
    }

    void drawTransparent(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            if (dynamic_cast<sofa::core::visual::ShaderElement *>(sofa) ||
                dynamic_cast<sofa::core::visual::Shader *>(sofa)) return;
            drawWithShaderElements(v, sofa, flag, true);
        }
    }

    void postDraw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            if (!dynamic_cast<sofa::core::visual::ShaderElement *>(sofa))
                v->bwdDraw(flag->get<SofaDisplayFlag>()->getVParams());
        }
    }

    void drawWithShaderElements(sofa::core::visual::VisualModel * model, sofa::core::objectmodel::BaseObject * object, gl::VisualFlags * flag, bool transparent) {
        auto * node = dynamic_cast<sofa::simulation::Node *>(object->getContext());
        auto * params = flag->get<SofaDisplayFlag>()->getVParams();
        auto * shader = activeShader(object);
        if (shader) shader->start();

        std::vector<sofa::core::visual::VisualModel *> elements;
        if (node) {
            for (auto * candidate : node->getNodeObjects<sofa::core::visual::VisualModel>()) {
                if (candidate == model || !dynamic_cast<sofa::core::visual::ShaderElement *>(candidate)) continue;
                clearTextureBinding(candidate);
                candidate->fwdDraw(params);
                bindMissingTexture(candidate);
                elements.push_back(candidate);
            }
        }

        if (transparent) model->drawTransparent(params);
        else model->drawVisual(params);

        for (auto it = elements.rbegin(); it != elements.rend(); ++it) (*it)->bwdDraw(params);
        if (shader) shader->stop();
    }

    static void clearTextureBinding(sofa::core::visual::VisualModel * element) {
        const std::string name = element->getClassName();
        if (name != "OglTexture" && name != "OglTexture2D") return;
        auto * unitData = element->findData("textureUnit");
        if (!unitData) return;
        const unsigned unit = static_cast<unsigned>(std::stoul(unitData->getValueString()));
        GLint previousUnit = GL_TEXTURE0;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &previousUnit);
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(previousUnit);
    }

    void bindMissingTexture(sofa::core::visual::VisualModel * element) {
        const std::string name = element->getClassName();
        if (name != "OglTexture" && name != "OglTexture2D") return;
        auto * unitData = element->findData("textureUnit");
        auto * fileData = dynamic_cast<sofa::core::objectmodel::DataFileName *>(element->findData("filename"));
        if (!unitData || !fileData) return;
        const unsigned unit = static_cast<unsigned>(std::stoul(unitData->getValueString()));
        GLint previousUnit = GL_TEXTURE0;
        GLint bound = 0;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &previousUnit);
        glActiveTexture(GL_TEXTURE0 + unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
        if (!bound) {
            auto & texture = m_fallbackTextures[element];
            if (!texture) {
                auto * image = sofa::helper::io::Image::Create(fileData->getFullPath().c_str());
                if (image) {
                    texture = std::make_unique<sofa::gl::Texture>(image, true, true, true, false);
                    texture->init();
                }
            }
            if (texture) texture->bind();
        }
        glActiveTexture(previousUnit);
    }

    static sofa::core::visual::Shader * activeShader(sofa::core::objectmodel::BaseObject * object) {
        auto * node = dynamic_cast<sofa::simulation::Node *>(object->getContext());
        auto * shader = node ? node->getShader() : nullptr;
        return shader && shader->isActive() ? shader : nullptr;
    }

    std::unordered_map<sofa::core::visual::VisualModel *, std::unique_ptr<sofa::gl::Texture>> m_fallbackTextures;

    static sofa::gl::DrawToolGL *getDrawTools()
    {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }
};

}
