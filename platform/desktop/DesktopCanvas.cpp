#include "DesktopCanvas.h"
#include <png.h>
#include <vector>

bool DesktopCanvas::load(const char* path)
{
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&image, path))
        return SDL_SetError("%s: %s", path, image.message);
    image.format = PNG_FORMAT_RGBA;
    std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr))
        return SDL_SetError("%s: %s", path, image.message);

    auto* surface = SDL_CreateSurfaceFrom(image.width, image.height,
        SDL_PIXELFORMAT_RGBA32, pixels.data(), image.width * 4);
    if (!surface) return false;
    if (atlas_) SDL_DestroyTexture(atlas_);
    atlas_ = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_DestroySurface(surface);
    return atlas_ && SDL_SetTextureBlendMode(atlas_, SDL_BLENDMODE_BLEND)
                  && SDL_SetTextureScaleMode(atlas_, SDL_SCALEMODE_NEAREST);
}

void DesktopCanvas::color(unsigned rgb)
{
    SDL_SetRenderDrawColor(renderer_, rgb >> 16, (rgb >> 8) & 255, rgb & 255, 255);
}

void DesktopCanvas::clear(unsigned rgb)
{
    color(rgb);
    SDL_RenderClear(renderer_);
}

void DesktopCanvas::sprite(SpriteRegion r, int x, int y, bool mirror)
{
    const SDL_FRect src{float(r.x), float(r.y), float(r.width), float(r.height)};
    const SDL_FRect dst{float(x), float(y), src.w, src.h};
    if (mirror) SDL_RenderTextureRotated(renderer_,atlas_,&src,&dst,0,nullptr,SDL_FLIP_HORIZONTAL);
    else SDL_RenderTexture(renderer_, atlas_, &src, &dst);
}

void DesktopCanvas::dot(int x, int y, unsigned rgb)
{
    color(rgb);
    constexpr int widths[] = {4, 6, 6, 6, 6, 4};
    for (int row = 0; row < 6; ++row)
    {
        const int w = widths[row];
        const SDL_FRect line{float(x - w/2), float(y - 3 + row), float(w), 1};
        SDL_RenderFillRect(renderer_, &line);
    }
}

void DesktopCanvas::fill(int x, int y, int width, int height, unsigned rgb)
{
    color(rgb);
    const SDL_FRect rect{float(x), float(y), float(width), float(height)};
    SDL_RenderFillRect(renderer_, &rect);
}

void DesktopCanvas::rotated(SpriteRegion r, int x, int y, int pivotX, int pivotY, float degrees, float scale)
{
    if (!degrees && scale==1) return sprite(r,x,y);
    const SDL_FRect src{float(r.x),float(r.y),float(r.width),float(r.height)};
    const SDL_FPoint pivot{(pivotX-x)*scale,(pivotY-y)*scale};
    const SDL_FRect dst{pivotX-pivot.x,pivotY-pivot.y,src.w*scale,src.h*scale};
    SDL_RenderTextureRotated(renderer_,atlas_,&src,&dst,degrees,&pivot,SDL_FLIP_NONE);
}
