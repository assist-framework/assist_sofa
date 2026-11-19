#pragma once

#include <assist/gl/visual/VisualFlags.h>

#include <sofa/component/visual/VisualModelImpl.h>
#include <sofa/core/objectmodel/DataFileName.h>
#include <sofa/geometry/Triangle.h>
#include <sofa/gl/gl.h>
#include <sofa/helper/io/Image.h>
#include <sofa/simulation/Node.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>

namespace assist::sofaplugin {

/**
 * Coloured bounce of the light 0 of a view: a secondary point light placed where the axis of the spot (attached to a
 * pose, LightFlags) first hits a SOFA visual model, tinted by the surface colour around the hit.
 *
 * Contract with the shader of the model (example: test/data/eus/shaders/organ_tex.frag):
 * - colour read from a triplanar texture on the rest position: components named by ShaderNames in the node of the
 *   model (without them the bounce is white);
 * - the shader declares the uniforms of ShaderNames (eye-space position, strength, radius, colours); without them it
 *   simply ignores the bounce.
 */
class SofaLightBounce {
public:
    struct ShaderNames {
        static constexpr const char* colorTexture = "colorTexture";    // OglTexture
        static constexpr const char* tileSize = "scaleTexture";        // OglFloatVariable, size of a tile
        static constexpr const char* restPosition = "restPosition";    // rest position and normal of the vertices
        static constexpr const char* restNormal = "restNormal";
        static constexpr const char* bounce = "assistLightBounce";     // vec4: eye-space position, strength
        static constexpr const char* previousBounce = "assistPreviousLightBounce";
        static constexpr const char* radius = "assistLightBounceRadius";
        static constexpr const char* color = "assistLightBounceColor";
        static constexpr const char* previousColor = "assistPreviousLightBounceColor";
    };

    struct Settings {
        std::string surface;   // absolute path of the SOFA visual model
        float strength;
        float radius;
        float offset;          // distance from the wall toward the light
        float sampleRadius;    // radius of the averaged texture patch
    };

    /// Once per frame and view, camera installed (the bounce is kept in eye space)
    void update(sofa::simulation::Node& root, const gl::LightFlags& lights, const Settings& settings)
    {
        if (settings.surface.empty() || !(settings.strength > 0.0f) || !(settings.radius > 0.0f)) {
            m_current.intensity = 0.0f;
            m_transition = 1.0f;
            m_frame = {};
            return;
        }

        const auto now = std::chrono::steady_clock::now();
        const float elapsed = m_frame.time_since_epoch().count() == 0
            ? 1.0f / 60.0f : std::chrono::duration<float>(now - m_frame).count();
        m_frame = now;
        m_transition = std::min(1.0f, m_transition + elapsed / 0.12f);

        const auto& spot = lights.d_scene_lights.getValue().getLights(0);
        gl::LightAttachment::Pose pose;
        const auto* mesh = findSurface(root, settings.surface);
        float target = 0.0f;
        Vec3f targetColor = m_current.color;
        if (mesh && spot.use && spot.spotCutoff < 90.0f && !spot.attach.empty() &&
            gl::LightAttachment::read(spot.attach, pose) && pose.oriented) {
            const Vec3d direction = pose.orientation.rotate(spot.attachDirection());
            const auto hit = firstIntersection(*mesh,
                sofa::type::Vec3d(pose.position[0], pose.position[1], pose.position[2]),
                sofa::type::Vec3d(direction[0], direction[1], direction[2]));
            if (hit.distance > 0.0) {
                const double offset = std::clamp<double>(settings.offset, 0.0, 0.5 * hit.distance);
                const Vec3d position = pose.position + direction * (hit.distance - offset);
                const double attenuation = 1.0 + std::max(0.0f, spot.attenuation) * hit.distance
                    + std::max(0.0f, spot.quadraticAttenuation) * hit.distance * hit.distance;
                target = static_cast<float>(settings.strength / attenuation);
                if (const auto* node = dynamic_cast<const sofa::simulation::Node*>(mesh->getContext()))
                    targetColor = surfaceColor(*node, hit, settings.sampleRadius);
                moveTo(position, std::max(2.0f, 0.2f * settings.radius), target, targetColor);
            }
        }

        const float blend = 1.0f - std::exp(-elapsed / 0.08f);
        m_current.color += (targetColor - m_current.color) * (m_current.intensity > 0.0f ? blend : 1.0f);
        m_current.intensity += blend * (target - m_current.intensity);
        if (target == 0.0f && m_current.intensity < 1e-4f)
            m_current.intensity = 0.0f;

        if (m_current.intensity > 0.0f || m_transition < 1.0f) {
            GLdouble view[16];
            glGetDoublev(GL_MODELVIEW_MATRIX, view);
            toEyeSpace(view, m_current);
            if (m_transition < 1.0f)
                toEyeSpace(view, m_previous);
        }
    }

    /// With the shader of the model started; visiblePass false (shadow, selection) switches the bounce off
    void applyUniforms(bool visiblePass, float radius) const
    {
        GLint program = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        if (!program)
            return;

        const GLint bounce = glGetUniformLocation(program, ShaderNames::bounce);
        if (bounce < 0)
            return;

        const auto submit = [visiblePass](GLint point, GLint color, const Light& light, float weight) {
            glUniform4f(point, light.eyePosition[0], light.eyePosition[1], light.eyePosition[2],
                visiblePass ? light.intensity * weight : 0.0f);
            glUniform3fv(color, 1, light.color.data());
        };
        // two points cross-fade when the hit jumps from one fold to another
        const float weight = m_transition * m_transition * (3.0f - 2.0f * m_transition);
        submit(bounce, glGetUniformLocation(program, ShaderNames::color), m_current, weight);
        submit(glGetUniformLocation(program, ShaderNames::previousBounce),
            glGetUniformLocation(program, ShaderNames::previousColor), m_previous, 1.0f - weight);
        glUniform1f(glGetUniformLocation(program, ShaderNames::radius), radius);
    }

private:
    using Image = sofa::helper::io::Image;
    using VisualModelImpl = sofa::component::visual::VisualModelImpl;

    struct Light {
        Vec3d worldPosition{};
        Vec3f eyePosition{};
        Vec3f color{1.0f, 1.0f, 1.0f};
        float intensity = 0.0f;
    };

    struct Hit {
        double distance = 0.0;
        std::array<std::size_t, 3> indices{};
        double u = 0.0;
        double v = 0.0;
    };

    /// Bilinear sampling of an 8-bit RGB(A) image, repeated or clamped, optionally converted from sRGB
    class TextureSampler {
    public:
        TextureSampler(Image& image, bool repeat, bool srgb)
            : m_image(image), m_pixels(image.getPixels()), m_repeat(repeat), m_srgb(srgb) {}

        /// Centre counted twice, plus four neighbours at radius
        Vec3f average(float u, float v, float radius) const
        {
            const auto center = sample(u, v);
            if (radius <= 0.0f)
                return center;
            return (center * 2.0f + sample(u - radius, v) + sample(u + radius, v) +
                    sample(u, v - radius) + sample(u, v + radius)) / 6.0f;
        }

    private:
        Vec3f sample(float u, float v) const
        {
            const int width = static_cast<int>(m_image.getWidth());
            const int height = static_cast<int>(m_image.getHeight());
            const float x = coordinate(u) * width - 0.5f;
            const float y = coordinate(v) * height - 0.5f;
            const int ix = static_cast<int>(std::floor(x));
            const int iy = static_cast<int>(std::floor(y));
            const float dx = x - ix;
            const float dy = y - iy;
            const int x0 = index(ix, width), x1 = index(ix + 1, width);
            const int y0 = index(iy, height), y1 = index(iy + 1, height);
            const Vec3f lower = texel(x0, y0) * (1.0f - dx) + texel(x1, y0) * dx;
            const Vec3f upper = texel(x0, y1) * (1.0f - dx) + texel(x1, y1) * dx;
            return lower * (1.0f - dy) + upper * dy;
        }

        float coordinate(float value) const
        {
            return m_repeat ? value - std::floor(value) : std::clamp(value, 0.0f, 1.0f);
        }

        int index(int value, int size) const
        {
            return m_repeat ? (value + size) % size : std::clamp(value, 0, size - 1);
        }

        Vec3f texel(int x, int y) const
        {
            const auto* pixel = m_pixels + std::size_t(y) * m_image.getLineSize() +
                std::size_t(x) * m_image.getBytesPerPixel();
            const auto format = m_image.getChannelFormat();
            const bool bgr = format == Image::BGR || format == Image::BGRA;
            Vec3f rgb(pixel[bgr ? 2 : 0], pixel[1], pixel[bgr ? 0 : 2]);
            rgb /= 255.0f;
            if (m_srgb)
                for (unsigned channel = 0; channel < 3; ++channel) {
                    const float value = rgb[channel];
                    rgb[channel] = value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
                }
            return rgb;
        }

        Image& m_image;
        const unsigned char* m_pixels;
        bool m_repeat;
        bool m_srgb;
    };

    template<class DataType>
    static const DataType* componentData(const sofa::core::objectmodel::Base* object, const char* name)
    {
        return object ? dynamic_cast<const DataType*>(object->findData(name)) : nullptr;
    }

    static const VisualModelImpl* findSurface(const sofa::simulation::Node& root, const std::string& path)
    {
        const auto separator = path.rfind('/');
        if (path.empty() || path.front() != '/' || separator == path.size() - 1)
            return nullptr;
        const auto* node = root.getNodeInGraph(separator == 0 ? "/" : path.substr(0, separator));
        return node ? dynamic_cast<const VisualModelImpl*>(node->getObject(path.substr(separator + 1))) : nullptr;
    }

    /// Nearest triangle hit by the ray (distance 0: none)
    static Hit firstIntersection(const VisualModelImpl& mesh, const sofa::type::Vec3d& origin,
                                 const sofa::type::Vec3d& direction)
    {
        const auto& vertices = mesh.getVertices();
        Hit nearest;
        for (const auto& triangle : mesh.getTriangles()) {
            if (std::max({triangle[0], triangle[1], triangle[2]}) >= vertices.size())
                continue;
            double distance, u, v;
            if (sofa::geometry::Triangle::rayIntersection(
                    sofa::type::Vec3d(vertices[triangle[0]]), sofa::type::Vec3d(vertices[triangle[1]]),
                    sofa::type::Vec3d(vertices[triangle[2]]), origin, direction, distance, u, v) &&
                std::isfinite(distance) && distance > 1e-4 &&
                (nearest.distance == 0.0 || distance < nearest.distance))
                nearest = {distance, {triangle[0], triangle[1], triangle[2]}, u, v};
        }
        return nearest;
    }

    /// Hand the bounce over to a new point; a jump of more than jumpDistance cross-fades from the old point
    void moveTo(const Vec3d& position, double jumpDistance, float& target, Vec3f& targetColor)
    {
        if (m_current.intensity > 0.0f && (position - m_current.worldPosition).norm() > jumpDistance) {
            if (m_transition == 1.0f) {
                m_previous = m_current;
                m_transition = 0.0f;
                m_current.color = targetColor;
            } else if ((position - m_previous.worldPosition).norm() <= jumpDistance) {
                std::swap(m_current, m_previous);
                m_transition = 1.0f - m_transition;
            } else {
                // keep both points until the current cross-fade can hand off to a third place
                target = m_current.intensity;
                targetColor = m_current.color;
                return;
            }
        }
        m_current.worldPosition = position;
    }

    /// Colour of the surface around the hit, read as the shader does (three rest-space projections)
    Vec3f surfaceColor(const sofa::simulation::Node& node, const Hit& hit, float sampleRadius)
    {
        using RestVectors = sofa::type::vector<sofa::type::Vec3f>;
        using sofa::core::objectmodel::Data;
        const Vec3f neutral(1.0f, 1.0f, 1.0f);
        const auto* texture = node.getObject(ShaderNames::colorTexture);
        const auto* textureFile = componentData<sofa::core::objectmodel::DataFileName>(texture, "filename");
        const auto* enabled = componentData<Data<bool>>(texture, "enabled");
        const auto* scale = componentData<Data<float>>(node.getObject(ShaderNames::tileSize), "value");
        const auto* restPositions = componentData<Data<RestVectors>>(node.getObject(ShaderNames::restPosition), "value");
        const auto* restNormals = componentData<Data<RestVectors>>(node.getObject(ShaderNames::restNormal), "value");
        if (!textureFile || !enabled || !enabled->getValue() || !scale || !restPositions || !restNormals)
            return neutral;

        const float tileSize = scale->getValue();
        const auto& positions = restPositions->getValue();
        const auto& normals = restNormals->getValue();
        const auto& indices = hit.indices;
        if (!(tileSize > 0.0f) ||
            *std::max_element(indices.begin(), indices.end()) >= std::min(positions.size(), normals.size()))
            return neutral;

        const auto& filename = textureFile->getFullPath();
        if (filename != m_texturePath) {
            m_texturePath = filename;
            m_texture.reset(filename.empty() ? nullptr : Image::Create(filename));
        }
        auto* image = m_texture.get();
        if (!image || image->getTextureType() != Image::TEXTURE_2D || image->getDataType() != Image::UNORM8 ||
            image->getChannelCount() < 3 || !image->getWidth() || !image->getHeight() || !image->getPixels())
            return neutral;

        const float b = static_cast<float>(hit.u);
        const float c = static_cast<float>(hit.v);
        const float a = 1.0f - b - c;
        const auto point = (positions[indices[0]] * a + positions[indices[1]] * b + positions[indices[2]] * c) / tileSize;
        const auto normal = normals[indices[0]] * a + normals[indices[1]] * b + normals[indices[2]] * c;
        Vec3f weights;
        for (unsigned axis = 0; axis < 3; ++axis) {
            const float squared = normal[axis] * normal[axis];
            weights[axis] = squared * squared;
        }
        const float sum = weights[0] + weights[1] + weights[2];
        if (!(sum > 0.0f) || !std::isfinite(sum) ||
            !std::isfinite(point[0]) || !std::isfinite(point[1]) || !std::isfinite(point[2]))
            return neutral;

        const float configuredRadius = sampleRadius / tileSize;
        const float radius = std::isfinite(configuredRadius) ? std::max(0.0f, configuredRadius) : 0.0f;
        const auto* repeat = componentData<Data<bool>>(texture, "repeat");
        const auto* srgb = componentData<Data<bool>>(texture, "srgbColorspace");
        const TextureSampler sampler(*image, repeat && repeat->getValue(), srgb && srgb->getValue());
        return (sampler.average(point[2], point[1], radius) * weights[0] +
                sampler.average(point[0], point[2], radius) * weights[1] +
                sampler.average(point[0], point[1], radius) * weights[2]) / sum;
    }

    static void toEyeSpace(const GLdouble* view, Light& light)
    {
        for (int i = 0; i < 3; ++i)
            light.eyePosition[i] = static_cast<float>(view[i] * light.worldPosition[0] + view[4 + i] *
                light.worldPosition[1] + view[8 + i] * light.worldPosition[2] + view[12 + i]);
    }

    std::chrono::steady_clock::time_point m_frame{};
    Light m_current;
    Light m_previous;
    float m_transition = 1.0f;
    std::string m_texturePath;
    std::shared_ptr<Image> m_texture;
};

}
