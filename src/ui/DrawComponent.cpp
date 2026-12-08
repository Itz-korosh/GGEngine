
#include "ui/DrawComponent.hpp"
#include "ui/Window.hpp"
#include "assetloader/BufferedImage.hpp"

#include <glad/glad.h>

namespace UI {

namespace {
    // Sets OpenGL's current drawing color.
    void SetColor(const RGBA& color)
    {
        GLRGBA c = color.ToGL();
        glColor4f(c.r, c.g, c.b, c.a);
    }

    // An RGB is just an RGBA that is fully visible.
    RGBA ToRGBA(const RGB& c)
    {
        return RGBA(c.r, c.g, c.b, 255);
    }
}

DrawComponent::DrawComponent(const Window& window)
    : m_window(window)
{
    // Make alpha (transparency) work.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// Maps OpenGL's coordinates to pixels: (0,0) top-left, (width,height) bottom-right.
void DrawComponent::SetupProjection() const
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, m_window.getWidth(), m_window.getHeight(), 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ---- ClearScreen ----

void DrawComponent::ClearScreen()
{
    ClearScreen(RGBA(0, 0, 0, 255));
}

void DrawComponent::ClearScreen(const RGB& color)
{
    ClearScreen(ToRGBA(color));
}

void DrawComponent::ClearScreen(const RGBA& color)
{
    GLRGBA c = color.ToGL();
    glClearColor(c.r, c.g, c.b, c.a);
    glClear(GL_COLOR_BUFFER_BIT);
}

// ---- DrawPixel ----

void DrawComponent::DrawPixel(const Vector::Vec2D& position, const RGB& color)
{
    DrawPixel(position, ToRGBA(color));
}

void DrawComponent::DrawPixel(const Vector::Vec2D& position, const RGBA& color)
{
    SetupProjection();
    SetColor(color);
    glPointSize(1.0f);
    glBegin(GL_POINTS);
        glVertex2f(position.x + 0.5f, position.y + 0.5f);   // +0.5 = center of the pixel
    glEnd();
}

// ---- DrawRect ----

void DrawComponent::DrawRect(const Vector::Vec2D& position, float width, float height, const RGB& color)
{
    DrawRect(position, width, height, ToRGBA(color));
}

void DrawComponent::DrawRect(const Vector::Vec2D& position, float width, float height, const RGBA& color)
{
    SetupProjection();
    SetColor(color);
    glBegin(GL_QUADS);
        glVertex2f(position.x,         position.y);
        glVertex2f(position.x + width, position.y);
        glVertex2f(position.x + width, position.y + height);
        glVertex2f(position.x,         position.y + height);
    glEnd();
}

// ---- DrawTriangle ----

void DrawComponent::DrawTriangle(const Vector::Vec3D& a, const Vector::Vec3D& b, const Vector::Vec3D& c, const RGB& color)
{
    DrawTriangle(a, b, c, ToRGBA(color));
}

void DrawComponent::DrawTriangle(const Vector::Vec3D& a, const Vector::Vec3D& b, const Vector::Vec3D& c, const RGBA& color)
{
    SetupProjection();
    SetColor(color);
    glBegin(GL_TRIANGLES);
        glVertex2f(a.x, a.y);   // z is ignored for now (see notes)
        glVertex2f(b.x, b.y);
        glVertex2f(c.x, c.y);
    glEnd();
}

// ---- DrawImage ----

void DrawComponent::DrawImage(
    const Vector::Vec2D& position,
    const assetloader::BufferedImage& image
) {
    DrawImage(
        position,
        image,
        static_cast<float>(image.width()),
        static_cast<float>(image.height())
    );
}

void DrawComponent::DrawImage(
    const Vector::Vec2D& position,
    const assetloader::BufferedImage& image,
    float width,
    float height
) {
    if (image.empty() || image.data() == nullptr)
        return;

    if (width <= 0.0f || height <= 0.0f)
        return;

    // Preserve the texture state that was active before this call.
    GLint previousTexture = 0;
    GLint previousUnpackAlignment = 4;

    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);

    const GLboolean textureWasEnabled = glIsEnabled(GL_TEXTURE_2D);

    GLuint texture = 0;
    glGenTextures(1, &texture);

    if (texture == 0)
        return;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        static_cast<GLsizei>(image.width()),
        static_cast<GLsizei>(image.height()),
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        image.data()
    );

    SetupProjection();

    // White tint means the original image colors are preserved.
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);

        // BufferedImage uses top-left as its first pixel.
        glTexCoord2f(0.0f, 0.0f);
        glVertex2f(position.x, position.y);

        glTexCoord2f(1.0f, 0.0f);
        glVertex2f(position.x + width, position.y);

        glTexCoord2f(1.0f, 1.0f);
        glVertex2f(position.x + width, position.y + height);

        glTexCoord2f(0.0f, 1.0f);
        glVertex2f(position.x, position.y + height);

    glEnd();

    // Restore the previous OpenGL texture state.
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);

    if (!textureWasEnabled)
        glDisable(GL_TEXTURE_2D);

    glDeleteTextures(1, &texture);
}

} // namespace UI
