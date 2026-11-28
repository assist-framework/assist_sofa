#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <assist/sofa/gl/SofaDisplayFlag.h>
#include <assist/sofa/gl/SofaVisualTool.h>
#include <assist/gl/GLContext.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/core/CollisionModel.h>
#include <sofa/core/visual/VisualParams.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/core/visual/Shader.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/core/topology/Topology.h>
#include <sofa/component/visual/VisualModelImpl.h>

#include <sofa/gl/DrawToolGL.h>

#include <algorithm>
#include <limits>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>


namespace assist::sofaplugin {

class SofaObjectDrawer
    : public gl::VisualModel<sofaplugin::AssistSofaObjectWrapper>
    , public SofaVisualTool {
public:

    typedef std::shared_ptr<SofaObjectDrawer> SPtr;

    SofaObjectDrawer(sofaplugin::AssistSofaObjectWrapper *o)
        : gl::VisualModel<sofaplugin::AssistSofaObjectWrapper>(o)
        , SofaVisualTool(o->getSofa())
    {
        // A SOFA drawer is still an ASSIST visual model.  The common Visual
        // switch therefore hides it globally, while the SOFA category below
        // keeps the more detailed SOFA-only controls available.
        addDisplayCategory(gl::ModelDisplayFlags::DEFAULT_VISUAL_CATEGORY, true);
        addDisplayCategory("SOFA", true);
        // Native SOFA topologies are diagnostic overlays, hidden by default.
        if (dynamic_cast<sofa::core::topology::Topology*>(o->getSofa()))
            addDisplayCategory("SOFA/Topology", false);
        if (dynamic_cast<sofa::core::CollisionModel*>(o->getSofa()))
            addDisplayCategory("SOFA/Collision", false);
    }

public:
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
        // SofaRootDrawer runs VisualInitVisitor for the whole SOFA tree.
        // Repeating initVisual here recreates OglTexture's GL texture while
        // its shader sampler still refers to the previous instance.
    }

    void preDraw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();
        traceTexture("pre-before", sofa);
        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            /*
             * Buffers only need to be updated during the normal rendering pass.
             * During the outline pass we still execute fwdDraw() because some
             * SOFA visual models use it to establish rendering state required
             * by drawVisual().
             */
            if (!flag->selectionMaskPass && !flag->shadowPass)
                v->updateVisual(flag->get<SofaDisplayFlag>()->getVParams());

            v->fwdDraw(flag->get<SofaDisplayFlag>()->getVParams());
        }
        traceTexture("pre-after", sofa);
    }

    void draw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        traceTexture("draw-before", sofa);

        // Non-visual SOFA objects often draw interaction/debug overlays;
        // exclude them from the light-depth shadow map.
        if (flag->shadowPass &&
            !dynamic_cast<sofa::core::visual::VisualModel*>(sofa))
            return;

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            auto* display = flag->get<SofaDisplayFlag>();
            if (!flag->selectionMaskPass && surfaceOpacity(*display, *sofa) < 1.0f)
                return;

            // SOFA's shader-textured model must be drawn with its own
            // node-local textures bound. The global ASSIST passes execute
            // fwdDraw() for ALL models before drawVisual() for ANY model;
            // otherwise every model samples the last OglTexture of the scene.
            // See the [ASSIST-GL-TEX] lifecycle trace from DirectSimulation_Human.
            auto* params = display->getVParams();
            ScopedShaderTextureState scoped(sofa, *display, !flag->shadowPass && !flag->selectionMaskPass);
            traceTexture("draw-scoped", sofa);
            v->drawVisual(params);
        }
        else {
            sofa->draw(flag->get<SofaDisplayFlag>()->getVParams());
        }
        traceTexture("draw-after", sofa);
    }

    void drawTransparent(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();
        traceTexture("transparent-before", sofa);
        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            auto* display = flag->get<SofaDisplayFlag>();
            auto* params = display->getVParams();
            const float opacity = flag->selectionMaskPass ? 1.0f : surfaceOpacity(*display, *sofa);
            if (opacity == 0.0f)
                return;

            ScopedShaderTextureState scoped(sofa, *display, !flag->shadowPass && !flag->selectionMaskPass);
            traceTexture("transparent-scoped", sofa);
            if (opacity < 1.0f)
                drawTranslucentSurface(*v, params, opacity);
            else
                v->drawTransparent(params);
        }
        traceTexture("transparent-after", sofa);
    }

    void postDraw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();
        traceTexture("post-before", sofa);
        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            v->bwdDraw(flag->get<SofaDisplayFlag>()->getVParams());
        }
        traceTexture("post-after", sofa);
    }

private:
    static float surfaceOpacity(const SofaDisplayFlag& display, const sofa::core::objectmodel::BaseObject& object)
    {
        const auto& path = display.d_translucentSurface.getValue();
        return !path.empty() && path == object.getPathName()
            ? std::clamp(display.d_surfaceOpacity.getValue(), 0.0f, 1.0f) : 1.0f;
    }

    static void drawTranslucentSurface(sofa::core::visual::VisualModel& model,
                                       const sofa::core::visual::VisualParams* params, float opacity)
    {
        // Draw both sides over the opaque scene. Preserve its depth buffer.
        glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_ENABLE_BIT | GL_POLYGON_BIT);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendColor(0.0f, 0.0f, 0.0f, opacity);
        glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        model.drawVisual(params);
        glCullFace(GL_BACK);
        model.drawVisual(params);
        glPopAttrib();
    }

    // Model-local replay of the SOFA VisualDrawVisitor state around shader
    // visual models only. Do not change GLContext's global pass scheduling:
    // other ASSIST renderers may depend on separate opaque/translucent passes.
    class ScopedShaderTextureState {
    public:
        ScopedShaderTextureState(
            sofa::core::objectmodel::BaseObject* object,
            SofaDisplayFlag& display, bool visiblePass)
            : m_params(display.getVParams())
        {
            if (!object || object->getClassName() != "OglShaderVisualModel")
                return;

            auto* node = dynamic_cast<sofa::simulation::Node*>(object->getContext());
            if (!node) return;

            // OglTexture is a separate SOFA VisualModel (not a material of
            // OglShaderVisualModel). Rebind ALL textures declared on this node,
            // including normal maps on textureUnit=2, just before the draw.
            for (auto* visual : node->visualModel) {
                if (!visual) continue;
                const std::string type = visual->getClassName();
                if (type != "OglTexture" && type != "OglTexture2D")
                    continue;
                visual->fwdDraw(m_params);
                m_textures.push_back(visual);
                SofaObjectDrawer::traceTexture("scope-bound-texture", visual);
            }
            SofaObjectDrawer::traceTexture("scope-after-textures", object);

            // Mirror SOFA's tag-filtered VisualDrawVisitor shader policy,
            // but only while the correct per-node textures are bound.
            m_shader = node->getShader(object->getTags());
            if (m_shader && m_shader->isActive()) {
                m_shader->start();
                m_shaderStarted = true;
                display.applyLightBounceUniforms(visiblePass);
            }
            SofaObjectDrawer::traceTexture("scope-after-shader", object);

            // OglFloat*Attribute / OglInt*Attribute components use
            // glVertexAttribPointer(index, ..., buffer offset 0).
            // They are separate SOFA VisualModels. The global preDraw pass
            // previously configured ALL nodes' vertex attributes before
            // ANY draw: the last node's buffers silently overwrote each
            // preceding model's restPosition/restNormal pointers even when
            // texture and GLSL program were corrected.
            //
            // Reapply only this model's node-local attributes directly
            // before drawVisual; disable them in reverse after drawing.
            for (auto* visual : node->visualModel) {
                if (!visual) continue;
                const std::string type = visual->getClassName();
                constexpr const char* suffix = "Attribute";
                constexpr std::size_t suffixLength = 9;
                if (type.compare(0, 3, "Ogl") != 0 ||
                    type.size() < suffixLength ||
                    type.compare(type.size() - suffixLength,
                                 suffixLength, suffix) != 0)
                    continue;

                visual->fwdDraw(m_params);
                m_attributes.push_back(visual);
            }
            SofaObjectDrawer::traceTexture("scope-after-attributes", object);
        }

        ScopedShaderTextureState(const ScopedShaderTextureState&) = delete;
        ScopedShaderTextureState& operator=(const ScopedShaderTextureState&) = delete;

        ~ScopedShaderTextureState()
        {
            for (auto it = m_attributes.rbegin();
                 it != m_attributes.rend(); ++it)
                (*it)->bwdDraw(m_params);
            if (m_shaderStarted)
                m_shader->stop();
            for (auto it = m_textures.rbegin(); it != m_textures.rend(); ++it)
                (*it)->bwdDraw(m_params);
        }

    private:
        sofa::core::visual::VisualParams* m_params;
        sofa::core::visual::Shader* m_shader = nullptr;
        bool m_shaderStarted = false;
        std::vector<sofa::core::visual::VisualModel*> m_textures;
        std::vector<sofa::core::visual::VisualModel*> m_attributes;
    };

    static void traceTexture(const char* stage,
                             sofa::core::objectmodel::BaseObject* object)
    {
        if (const char* toggle = std::getenv("ASSIST_GL_TEXTURE_DIAGNOSTICS");
            !toggle || toggle[0] != '1') return;
        if (!object) return;
        const std::string type = object->getClassName();
        if (type != "OglShaderVisualModel" && type != "OglShader" &&
            type != "OglTexture" && type != "OglTexture2D" &&
            type != "OglModel") return;

        static std::map<std::string,
                        std::set<const sofa::core::objectmodel::BaseObject*> > chosen;
        auto& models = chosen[type];
        if (!models.count(object)) {
            // Bounded once-per-stage trace of representative scene objects.
            // Capture diaphragm/liver plus several other shader contexts.
            if (models.size() >= 6) return;
            models.insert(object);
        }
        static std::set<std::string> once;
        const std::string key = std::to_string(
            reinterpret_cast<std::uintptr_t>(object)) + ":" + stage;
        if (!once.insert(key).second) return;

        GLint program = 0, fbo = 0, previousUnit = GL_TEXTURE0, maxUnits = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &previousUnit);
        glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &maxUnits);
        // GL active texture is restored before returning. Inspect both
        // texture0 and texture1: SOFA OglTexture defaults to unit 1.
        struct Unit { GLint binding = 0; bool enabled = false; bool valid = false; };
        Unit units[2];
        for (int i = 0; i < 2 && i < maxUnits; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &units[i].binding);
            units[i].enabled = glIsEnabled(GL_TEXTURE_2D) == GL_TRUE;
            units[i].valid = units[i].binding > 0 &&
                             glIsTexture(GLuint(units[i].binding)) == GL_TRUE;
        }
        glActiveTexture(GLenum(previousUnit));

        static unsigned sequence = 0;
        std::cerr << "[ASSIST-GL-TEX] #" << ++sequence
                  << " stage=" << stage
                  << " object=" << object->getPathName()
                  << " type=" << type
                  << " program=" << program
                  << " fbo=" << fbo
                  << " activeUnit=" << (previousUnit - GLint(GL_TEXTURE0))
                  << " u0=" << units[0].binding << "/" << units[0].valid
                  << "/" << units[0].enabled
                  << " u1=" << units[1].binding << "/" << units[1].valid
                  << "/" << units[1].enabled;

        // Include the runtime SOFA Data value at every relevant lifecycle
        // stage, not only the init-time texture declaration. A texture that
        // was created successfully may later be disabled or skipped by
        // OglTexture::fwdDraw() (which checks its Data<bool> enabled).
        if (type == "OglTexture" || type == "OglTexture2D") {
            for (const char* name : {"enabled", "textureUnit", "indexShader", "id"}) {
                if (const auto* data = object->findData(name))
                    std::cerr << " " << name << "=" << data->getValueString();
            }
        }

        // Texture unit 2 matters for normal maps. Record it both after
        // each OglTexture::fwdDraw and after shader / attribute activation:
        // this pinpoints exactly which stage drops the normal-map binding.
        if (std::strstr(stage, "scope-") ||
            (type == "OglShaderVisualModel" &&
             !std::strcmp(stage, "draw-scoped"))) {
            GLint originalUnit = GL_TEXTURE0, unit2Binding = 0, width2 = 0;
            glGetIntegerv(GL_ACTIVE_TEXTURE, &originalUnit);
            glActiveTexture(GL_TEXTURE2);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &unit2Binding);
            const bool unit2Enabled = glIsEnabled(GL_TEXTURE_2D) == GL_TRUE;
            if (unit2Binding > 0)
                glGetTexLevelParameteriv(GL_TEXTURE_2D, 0,
                                         GL_TEXTURE_WIDTH, &width2);
            glActiveTexture(GLenum(originalUnit));
            std::cerr << " scopedU2=" << unit2Binding
                      << "/" << (unit2Binding > 0 &&
                                  glIsTexture(GLuint(unit2Binding)) == GL_TRUE)
                      << "/" << unit2Enabled
                      << " width2=" << width2;
        }

        // Observe shader-input buffer associations *during* the draw,
        // not in another pass. A nonzero program and correct 2D texture
        // alone do not guarantee that restPosition/restNormal reference
        // the correct model's vertex buffers.
        if (program > 0 && !std::strcmp(stage, "draw-scoped") &&
            type == "OglShaderVisualModel") {
            GLfloat ld[4] = {}, la[4] = {}, md[4] = {}, ma[4] = {}, globalAmbient[4] = {};
            glGetLightfv(GL_LIGHT0, GL_DIFFUSE, ld);
            glGetLightfv(GL_LIGHT0, GL_AMBIENT, la);
            glGetMaterialfv(GL_FRONT, GL_DIFFUSE, md);
            glGetMaterialfv(GL_FRONT, GL_AMBIENT, ma);
            glGetFloatv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
            std::cerr << " lighting=" << (glIsEnabled(GL_LIGHTING) != 0)
                      << " light0=" << (glIsEnabled(GL_LIGHT0) != 0)
                      << " L0diff=" << ld[0] << "," << ld[1] << "," << ld[2]
                      << " L0amb=" << la[0] << "," << la[1] << "," << la[2]
                      << " frontDiff=" << md[0] << "," << md[1] << "," << md[2]
                      << " frontAmb=" << ma[0] << "," << ma[1] << "," << ma[2]
                      << " globalAmb=" << globalAmbient[0] << "," << globalAmbient[1] << "," << globalAmbient[2];
            GLint activeAttributes = 0;
            glGetProgramiv(GLuint(program), GL_ACTIVE_ATTRIBUTES,
                           &activeAttributes);
            for (GLint i = 0; i < activeAttributes && i < 12; ++i) {
                GLchar name[128] = {};
                GLsizei nameLength = 0;
                GLint components = 0;
                GLenum attrType = 0;
                glGetActiveAttrib(GLuint(program), GLuint(i),
                                  GLsizei(sizeof(name)), &nameLength,
                                  &components, &attrType, name);
                if (nameLength <= 0) continue;
                GLint location = glGetAttribLocation(GLuint(program), name);
                GLint buffer = 0, enabled = 0;
                if (location >= 0) {
                    glGetVertexAttribiv(GLuint(location),
                                       GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,
                                       &buffer);
                    glGetVertexAttribiv(GLuint(location),
                                       GL_VERTEX_ATTRIB_ARRAY_ENABLED,
                                       &enabled);
                }
                std::cerr << " attr(" << name << ",loc=" << location
                          << ",vbo=" << buffer << ",enabled=" << enabled
                          << ")";
            }

            // Inspect GLSL sampler/unit configuration while the program
            // is CURRENT, rather than infer binding correctness from a
            // nonzero program ID or from fixed-function GL_TEXTURE_2D.
            // Bound the count to keep default diagnostics manageable.
            GLint activeUniforms = 0;
            glGetProgramiv(GLuint(program), GL_ACTIVE_UNIFORMS, &activeUniforms);
            for (GLint i = 0; i < activeUniforms && i < 32; ++i) {
                GLchar uniformName[128] = {};
                GLsizei uniformNameLength = 0;
                GLint uniformArraySize = 0;
                GLenum uniformType = 0;
                glGetActiveUniform(GLuint(program), GLuint(i),
                                   GLsizei(sizeof(uniformName)),
                                   &uniformNameLength, &uniformArraySize,
                                   &uniformType, uniformName);
                if (uniformNameLength <= 0) continue;
                const GLint location = glGetUniformLocation(
                    GLuint(program), uniformName);
                if (location < 0) continue;

                // Samplers must point to the texture unit used by the
                // corresponding OglTexture. Scalar/vector uniforms affect
                // color, normals, procedural texture coordinates and light.
                if (uniformType == GL_SAMPLER_2D ||
                    uniformType == GL_SAMPLER_CUBE ||
                    uniformType == GL_INT || uniformType == GL_BOOL) {
                    GLint value = -1;
                    glGetUniformiv(GLuint(program), location, &value);
                    std::cerr << " uniform(" << uniformName
                              << ",type=0x" << std::hex << uniformType
                              << std::dec << ",unitOrInt=" << value << ")";
                } else if (uniformType == GL_FLOAT ||
                           uniformType == GL_FLOAT_VEC2 ||
                           uniformType == GL_FLOAT_VEC3 ||
                           uniformType == GL_FLOAT_VEC4) {
                    GLfloat values[4] = {};
                    glGetUniformfv(GLuint(program), location, values);
                    std::cerr << " uniform(" << uniformName
                              << ",floats=" << values[0];
                    if (uniformType != GL_FLOAT) std::cerr << "," << values[1];
                    if (uniformType == GL_FLOAT_VEC3 ||
                        uniformType == GL_FLOAT_VEC4)
                        std::cerr << "," << values[2];
                    if (uniformType == GL_FLOAT_VEC4)
                        std::cerr << "," << values[3];
                    std::cerr << ")";
                } else if (uniformType == GL_FLOAT_MAT4 &&
                           (std::strstr(uniformName, "model") ||
                            std::strstr(uniformName, "Model"))) {
                    GLfloat matrix[16] = {};
                    glGetUniformfv(GLuint(program), location, matrix);
                    std::cerr << " uniform(" << uniformName
                              << ",diagonal=" << matrix[0] << ","
                              << matrix[5] << "," << matrix[10] << ","
                              << matrix[15] << ")";
                }
            }

            GLint previous = GL_TEXTURE0, tex2 = 0;
            glGetIntegerv(GL_ACTIVE_TEXTURE, &previous);
            glActiveTexture(GL_TEXTURE2);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex2);
            glActiveTexture(GLenum(previous));
            std::cerr << " u2=" << tex2;
        }

        // These are SOFA Data declarations, NOT proof of GPU upload success.
        if (!std::strcmp(stage, "init-after")) {
            for (const char* name : {"filename", "textureUnit",
                                     "fileVertexShaders", "fileFragmentShaders",
                                     "turnOn", "passive", "texturename"}) {
                if (const auto* data = object->findData(name)) {
                    std::string value = data->getValueString();
                    if (value.size() > 140) value.resize(140);
                    std::cerr << " " << name << "=" << value;
                }
            }
        }
        std::cerr << '\n';
    }

public:
    static sofa::gl::DrawToolGL *getDrawTools()
    {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }
};

}
