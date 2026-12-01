#include "modules/plot/export.h"

#include <png.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace modules::plot {
namespace {
void validateScene(const ExportScene& scene) {
    if (!std::isfinite(scene.width) || !std::isfinite(scene.height) || scene.width <= 0 || scene.height <= 0)
        throw std::invalid_argument("plot: invalid export scene size");
    const auto validColor = [](const std::array<float, 4>& color) {
        for (float c : color)
            if (!std::isfinite(c) || c < 0 || c > 1) throw std::invalid_argument("plot: invalid export color");
    };
    validColor(scene.background);
    for (const auto& path : scene.paths) {
        validColor(path.color);
        if (!std::isfinite(path.lineWidth) || path.lineWidth < 0)
            throw std::invalid_argument("plot: invalid export line width");
        const auto validatePoints = [](const auto& points) {
            for (const auto point : points)
                if (!std::isfinite(point.x) || !std::isfinite(point.y))
                    throw std::invalid_argument("plot: invalid export path coordinate");
        };
        validatePoints(path.points);
        for (const auto& subpath : path.subpaths)
            validatePoints(subpath);
    }
    for (const auto& text : scene.texts) {
        validColor(text.color);
        if (!std::isfinite(text.fontSize) || text.fontSize <= 0 || !std::isfinite(text.position.x) ||
            !std::isfinite(text.position.y) || !std::isfinite(text.width) || text.width < 0)
            throw std::invalid_argument("plot: invalid export text");
    }
    for (const auto& raster : scene.rasters)
        if (!raster.pixelWidth || !raster.pixelHeight || !std::isfinite(raster.width) ||
            !std::isfinite(raster.height) || raster.width <= 0 || raster.height <= 0 ||
            !std::isfinite(raster.position.x) || !std::isfinite(raster.position.y) ||
            std::uint64_t(raster.pixelWidth) * raster.pixelHeight > std::numeric_limits<std::size_t>::max() / 4 ||
            std::uint64_t(raster.pixelWidth) * raster.pixelHeight * 4 != raster.rgba.size())
            throw std::invalid_argument("plot: invalid export raster");
}
std::vector<unsigned char> pngBytes(const ExportRaster& raster) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = raster.pixelWidth;
    image.height = raster.pixelHeight;
    image.format = PNG_FORMAT_RGBA;
    png_alloc_size_t size = 0;
    if (!png_image_write_to_memory(&image, nullptr, &size, 0, raster.rgba.data(), 0, nullptr))
        throw std::runtime_error("plot: PNG memory size failed");
    std::vector<unsigned char> result(size);
    if (!png_image_write_to_memory(&image, result.data(), &size, 0, raster.rgba.data(), 0, nullptr))
        throw std::runtime_error("plot: PNG memory write failed");
    result.resize(size);
    return result;
}
std::string base64(const std::vector<unsigned char>& bytes) {
    static constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string result;
    result.reserve((bytes.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const auto a = bytes[i];
        const auto b = i + 1 < bytes.size() ? bytes[i + 1] : 0;
        const auto c = i + 2 < bytes.size() ? bytes[i + 2] : 0;
        result += alphabet[a >> 2]; result += alphabet[((a & 3) << 4) | (b >> 4)];
        result += i + 1 < bytes.size() ? alphabet[((b & 15) << 2) | (c >> 6)] : '=';
        result += i + 2 < bytes.size() ? alphabet[c & 63] : '=';
    }
    return result;
}
std::string escapePdf(const std::string& value) {
    std::string result;
    for (unsigned char c : value) {
        if (c == '(' || c == ')' || c == '\\') result += '\\';
        if (c == '\r' || c == '\n') result += ' ';
        else result += char(c);
    }
    return result;
}
double helveticaWidth(const std::string& text, double size) {
    // PDF 内置 Helvetica 的 ASCII 字宽，单位为 1/1000 em；用于匹配 UI 已测量的布局宽度。
    static constexpr int widths[] = {
        278,278,355,556,556,889,667,191,333,333,389,584,278,333,278,278,
        556,556,556,556,556,556,556,556,556,556,278,278,584,584,584,556,
        1015,667,667,722,722,667,611,778,722,278,500,667,556,833,722,778,
        667,778,722,667,611,722,667,944,667,667,611,278,278,278,469,556,
        333,556,556,500,556,556,278,556,556,222,222,500,222,833,556,556,
        556,556,333,500,278,556,500,722,500,500,500,334,260,334,584
    };
    double width = 0;
    for (unsigned char c : text) {
        width += c >= 32 && c <= 126 ? widths[c - 32] : 556;
    }
    return width * size / 1000;
}
std::string pdfNumber(double value) {
    if (!std::isfinite(value))
        throw std::invalid_argument("plot: unrepresentable PDF coordinate");
    char buffer[64];
    const auto end = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general,
                                   std::numeric_limits<double>::max_digits10);
    if (end.ec != std::errc{})
        throw std::runtime_error("plot: PDF number serialization failed");
    std::string result(buffer, end.ptr);
    const auto e = result.find('e');
    if (e == std::string::npos)
        return result;
    const int exponent = std::stoi(result.substr(e + 1));
    std::string digits = result.substr(0, e);
    const std::string sign = digits.front() == '-' ? "-" : "";
    if (!sign.empty())
        digits.erase(0, 1);
    const auto dot = digits.find('.');
    const int point = static_cast<int>(dot == std::string::npos ? digits.size() : dot) + exponent;
    if (dot != std::string::npos)
        digits.erase(dot, 1);
    // PDF 不允许指数记法；展开十进制点而不是固定小数位截断微小坐标。
    if (point <= 0)
        return sign + "0." + std::string(-point, '0') + digits;
    if (point >= static_cast<int>(digits.size()))
        return sign + digits + std::string(point - digits.size(), '0');
    digits.insert(static_cast<std::size_t>(point), 1, '.');
    return sign + digits;
}
std::string color(std::array<float, 4> value) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << "rgb(" << int(std::clamp(value[0], 0.f, 1.f) * 255) << "," << int(std::clamp(value[1], 0.f, 1.f) * 255)
           << "," << int(std::clamp(value[2], 0.f, 1.f) * 255) << ")";
    return stream.str();
}
std::string escapeXml(const std::string& text) {
    std::string result;
    for (const char character : text) {
        if (character == '&') result += "&amp;";
        else if (character == '<') result += "&lt;";
        else if (character == '>') result += "&gt;";
        else if (character == '"') result += "&quot;";
        else result += character;
    }
    return result;
}
void checkFile(const std::ofstream& file, const char* message) {
    if (!file)
        throw std::runtime_error(message);
}
} // namespace

void writeSvg(const ExportScene& scene, const std::string& filename) {
    validateScene(scene);
    std::ofstream file(filename, std::ios::binary);
    checkFile(file, "plot: cannot open SVG output");
    file.imbue(std::locale::classic());
    file << std::setprecision(std::numeric_limits<double>::max_digits10);
    file << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << scene.width << "\" height=\"" << scene.height
         << "\" viewBox=\"0 0 " << scene.width << " " << scene.height << "\">\n";
    file << "<rect width=\"100%\" height=\"100%\" fill=\"" << color(scene.background)
         << "\" fill-opacity=\"" << scene.background[3] << "\"/>\n";
    for (const auto& raster : scene.rasters)
        file << "<image x=\"" << raster.position.x << "\" y=\"" << raster.position.y
             << "\" width=\"" << raster.width << "\" height=\"" << raster.height
             << "\" preserveAspectRatio=\"none\" href=\"data:image/png;base64," << base64(pngBytes(raster)) << "\"/>\n";
    for (const auto& path : scene.paths) {
        file << "<path d=\"";
        const auto contour = [&](const auto& points) {
            if (points.empty()) return;
            file << "M " << points.front().x << " " << points.front().y;
            for (std::size_t index = 1; index < points.size(); ++index)
                file << " L " << points[index].x << " " << points[index].y;
            if (path.closed) file << " Z ";
        };
        contour(path.points);
        for (const auto& subpath : path.subpaths) contour(subpath);
        file << "\" fill=\"" << (path.filled ? color(path.color) : "none") << "\" stroke=\""
             << color(path.color) << "\" stroke-width=\"" << path.lineWidth << "\" opacity=\""
             << path.color[3] << "\"/>\n";
    }
    for (const auto& text : scene.texts) {
        file << "<text x=\"" << text.position.x << "\" y=\"" << text.position.y << "\" font-size=\""
             << text.fontSize << "\" fill=\"" << color(text.color) << "\" fill-opacity=\"" << text.color[3]
             << "\"";
        if (text.width > 0) file << " textLength=\"" << text.width << "\" lengthAdjust=\"spacingAndGlyphs\"";
        file << ">" << escapeXml(text.text) << "</text>\n";
    }
    file << "</svg>\n";
    checkFile(file, "plot: failed writing SVG output");
}
void writePdf(const ExportScene& scene, const std::string& filename) {
    validateScene(scene);
    std::ostringstream content;
    content.imbue(std::locale::classic());
    content << "q /Background gs " << pdfNumber(scene.background[0]) << " " << pdfNumber(scene.background[1])
            << " " << pdfNumber(scene.background[2]) << " rg 0 0 " << pdfNumber(scene.width) << " "
            << pdfNumber(scene.height) << " re f Q\n";
    for (std::size_t i = 0; i < scene.rasters.size(); ++i) {
        const auto& r = scene.rasters[i];
        content << "q " << pdfNumber(r.width) << " 0 0 " << pdfNumber(r.height) << " "
                << pdfNumber(r.position.x) << " " << pdfNumber(scene.height - r.position.y - r.height)
                << " cm /Im" << i << " Do Q\n";
    }
    for (std::size_t i = 0; i < scene.paths.size(); ++i) {
        const auto& path = scene.paths[i];
        content << "q /Path" << i << " gs " << pdfNumber(path.color[0]) << " " << pdfNumber(path.color[1])
                << " " << pdfNumber(path.color[2]) << " RG " << pdfNumber(path.lineWidth) << " w\n"
                << pdfNumber(path.color[0]) << " " << pdfNumber(path.color[1]) << " "
                << pdfNumber(path.color[2]) << " rg\n";
        const auto contour = [&](const auto& points) {
            if (points.empty()) return;
            content << pdfNumber(points.front().x) << " " << pdfNumber(scene.height - points.front().y) << " m\n";
            for (std::size_t index = 1; index < points.size(); ++index)
                content << pdfNumber(points[index].x) << " "
                        << pdfNumber(scene.height - points[index].y) << " l\n";
            if (path.closed) content << "h\n";
        };
        contour(path.points);
        for (const auto& subpath : path.subpaths) contour(subpath);
        content << (path.filled ? (path.lineWidth == 0 ? "f\nQ\n" : "B\nQ\n") : "S\nQ\n");
    }
    for (std::size_t i = 0; i < scene.texts.size(); ++i) {
        const auto& text = scene.texts[i];
        content << "q /Text" << i << " gs " << pdfNumber(text.color[0]) << " " << pdfNumber(text.color[1])
                << " " << pdfNumber(text.color[2]) << " rg BT /F1 " << pdfNumber(text.fontSize) << " Tf ";
        const double naturalWidth = helveticaWidth(text.text, text.fontSize);
        if (text.width > 0 && naturalWidth > 0) content << pdfNumber(text.width / naturalWidth * 100) << " Tz ";
        content << pdfNumber(text.position.x) << " " << pdfNumber(scene.height - text.position.y) << " Td ("
                << escapePdf(text.text) << ") Tj ET Q\n";
    }
    const std::string stream = content.str();
    std::ofstream file(filename, std::ios::binary);
    checkFile(file, "plot: cannot open PDF output");
    file.imbue(std::locale::classic());
    const auto objectCount = 5 + scene.rasters.size() * 2;
    std::vector<std::streamoff> offsets(objectCount + 1);
    file << "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";
    auto object = [&](int number, const std::string& body) {
        offsets[number] = file.tellp();
        file << number << " 0 obj\n" << body << "\nendobj\n";
    };
    object(1, "<< /Type /Catalog /Pages 2 0 R >>");
    object(2, "<< /Type /Pages /Kids [3 0 R] /Count 1 >>");
    std::string resources = " /XObject <<";
    for (std::size_t i = 0; i < scene.rasters.size(); ++i)
        resources += " /Im" + std::to_string(i) + " " + std::to_string(6 + i * 2) + " 0 R";
    const auto number = pdfNumber;
    resources +=
        " >> /ExtGState << /Background << /Type /ExtGState /ca " + number(scene.background[3]) + " >>";
    const auto alphaState = [&](const std::string& name, float alpha) {
        resources +=
            " /" + name + " << /Type /ExtGState /CA " + number(alpha) + " /ca " + number(alpha) + " >>";
    };
    for (std::size_t i = 0; i < scene.paths.size(); ++i)
        alphaState("Path" + std::to_string(i), scene.paths[i].color[3]);
    for (std::size_t i = 0; i < scene.texts.size(); ++i)
        alphaState("Text" + std::to_string(i), scene.texts[i].color[3]);
    resources += " >>";
    object(3, "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " + number(scene.width) + " " +
                  number(scene.height) + "] /Resources << /Font << /F1 4 0 R >>" + resources +
                  " >> /Contents 5 0 R >>");
    object(4, "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>");
    object(5, "<< /Length " + std::to_string(stream.size()) + " >>\nstream\n" + stream + "endstream");
    for (std::size_t i = 0; i < scene.rasters.size(); ++i) {
        const auto& r = scene.rasters[i];
        std::string rgb, alpha;
        rgb.reserve(r.rgba.size() / 4 * 3); alpha.reserve(r.rgba.size() / 4);
        for (std::size_t p = 0; p < r.rgba.size(); p += 4) {
            rgb.append(reinterpret_cast<const char*>(r.rgba.data() + p), 3);
            alpha += static_cast<char>(r.rgba[p + 3]);
        }
        const std::string dimensions = " /Width " + std::to_string(r.pixelWidth) + " /Height " + std::to_string(r.pixelHeight);
        object(static_cast<int>(6 + i * 2), "<< /Type /XObject /Subtype /Image" + dimensions +
            " /ColorSpace /DeviceRGB /BitsPerComponent 8 /SMask " + std::to_string(7 + i * 2) +
            " 0 R /Length " + std::to_string(rgb.size()) + " >>\nstream\n" + rgb + "\nendstream");
        object(static_cast<int>(7 + i * 2), "<< /Type /XObject /Subtype /Image" + dimensions +
            " /ColorSpace /DeviceGray /BitsPerComponent 8 /Length " + std::to_string(alpha.size()) +
            " >>\nstream\n" + alpha + "\nendstream");
    }
    const auto xref = file.tellp();
    file << "xref\n0 " << objectCount + 1 << "\n0000000000 65535 f \n";
    for (std::size_t index = 1; index <= objectCount; ++index) file << std::setw(10) << std::setfill('0') << offsets[index] << " 00000 n \n";
    file << "trailer << /Size " << objectCount + 1 << " /Root 1 0 R >>\nstartxref\n" << xref << "\n%%EOF\n";
    checkFile(file, "plot: failed writing PDF output");
}
void writePng(const std::string& filename, std::uint32_t width, std::uint32_t height,
              const std::vector<std::uint8_t>& rgba, double dpi) {
    if (!width || !height || std::uint64_t(width) * height > std::numeric_limits<std::size_t>::max() / 4 ||
        rgba.size() != std::size_t(width) * height * 4 || !std::isfinite(dpi) || dpi <= 0 || dpi > 1000000)
        throw std::invalid_argument("plot: invalid PNG image");
    std::vector<png_bytep> rows(height);
    for (std::uint32_t row = 0; row < height; ++row) rows[row] = const_cast<png_bytep>(rgba.data() + std::size_t(row) * width * 4);
    FILE* raw = std::fopen(filename.c_str(), "wb");
    if (!raw) throw std::runtime_error("plot: cannot open PNG output");
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);
    if (!png || !info) { if (png) png_destroy_write_struct(&png, &info); std::fclose(raw); throw std::runtime_error("plot: PNG initialization failed"); }
    if (setjmp(png_jmpbuf(png))) { png_destroy_write_struct(&png, &info); std::fclose(raw); throw std::runtime_error("plot: PNG write failed"); }
    png_init_io(png, raw);
    png_set_IHDR(png, info, width, height, 8, PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    const png_uint_32 pixelsPerMeter = static_cast<png_uint_32>(dpi / 0.0254);
    png_set_pHYs(png, info, pixelsPerMeter, pixelsPerMeter, PNG_RESOLUTION_METER);
    png_write_info(png, info);
    png_write_image(png, rows.data());
    png_write_end(png, nullptr);
    png_destroy_write_struct(&png, &info);
    std::fclose(raw);
}
void writeRasterPng(const ExportScene& scene, const std::string& filename, const std::string& fontFile,
                    double dpi, std::size_t budgetBytes) {
    validateScene(scene);
    if (!scene.paths.empty() || scene.width > 32768 || scene.height > 32768)
        throw std::invalid_argument("plot: raster PNG requires raster/text layers and bounded dimensions");
    const auto width = static_cast<std::uint32_t>(std::ceil(scene.width));
    const auto height = static_cast<std::uint32_t>(std::ceil(scene.height));
    if (std::uint64_t(width) * height > budgetBytes / 4)
        throw std::length_error("plot: PNG raster budget exceeded");
    std::vector<std::uint8_t> pixels(std::size_t(width) * height * 4);
    for (std::size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<std::uint8_t>(std::lround(std::clamp(scene.background[i % 4], 0.f, 1.f) * 255));
    auto blend = [&](int x, int y, std::array<float, 4> color) {
        if (x < 0 || y < 0 || x >= static_cast<int>(width) || y >= static_cast<int>(height)) return;
        const auto p = (std::size_t(y) * width + x) * 4;
        const double destination = pixels[p + 3] / 255.0;
        const double alpha = color[3] + destination * (1 - color[3]);
        for (int c = 0; c < 3; ++c) {
            const double value = color[c] * color[3] + pixels[p + c] / 255.0 * destination * (1 - color[3]);
            pixels[p + c] = std::uint8_t(std::lround(std::clamp(alpha > 0 ? value / alpha : 0.0, 0.0, 1.0) * 255));
        }
        pixels[p + 3] = std::uint8_t(std::lround(std::clamp(alpha, 0.0, 1.0) * 255));
    };
    for (const auto& r : scene.rasters) {
        for (std::uint32_t y = 0; y < height; ++y) for (std::uint32_t x = 0; x < width; ++x) {
            const double u = (x + 0.5 - r.position.x) / r.width, v = (y + 0.5 - r.position.y) / r.height;
            if (u < 0 || v < 0 || u >= 1 || v >= 1) continue;
            const auto source = (std::size_t(v * r.pixelHeight) * r.pixelWidth + std::size_t(u * r.pixelWidth)) * 4;
            std::array<float, 4> color;
            for (int c = 0; c < 4; ++c) color[c] = r.rgba[source + c] / 255.f;
            blend(static_cast<int>(x), static_cast<int>(y), color);
        }
    }
    struct Font {
        FT_Library library = nullptr;
        FT_Face face = nullptr;
        ~Font() { if (face) FT_Done_Face(face); if (library) FT_Done_FreeType(library); }
    } font;
    if (!scene.texts.empty() && (FT_Init_FreeType(&font.library) || FT_New_Face(font.library, fontFile.c_str(), 0, &font.face)))
        throw std::runtime_error("plot: cannot load PNG export font");
    for (const auto& text : scene.texts) {
        if (!std::isfinite(text.fontSize) || text.fontSize <= 0 || text.fontSize > 4096 ||
            !std::isfinite(text.position.x) || !std::isfinite(text.position.y))
            throw std::invalid_argument("plot: invalid export text");
        if (FT_Set_Pixel_Sizes(font.face, 0, static_cast<FT_UInt>(std::ceil(text.fontSize))))
            throw std::runtime_error("plot: cannot size PNG export font");
        double cursor = text.position.x;
        FT_UInt previous = 0;
        for (std::size_t i = 0; i < text.text.size();) {
            const auto first = static_cast<unsigned char>(text.text[i++]);
            unsigned long code = first; int count = 0;
            if (first >= 0xC2 && first <= 0xDF) { code = first & 31; count = 1; }
            else if (first >= 0xE0 && first <= 0xEF) { code = first & 15; count = 2; }
            else if (first >= 0xF0 && first <= 0xF4) { code = first & 7; count = 3; }
            else if (first >= 0x80) throw std::invalid_argument("plot: invalid UTF-8 text");
            for (int k = 0; k < count; ++k) {
                if (i >= text.text.size() || (static_cast<unsigned char>(text.text[i]) & 0xC0) != 0x80)
                    throw std::invalid_argument("plot: incomplete UTF-8 text");
                code = (code << 6) | (static_cast<unsigned char>(text.text[i++]) & 63);
            }
            if ((count == 1 && code < 0x80) || (count == 2 && code < 0x800) ||
                (count == 3 && code < 0x10000) || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
                throw std::invalid_argument("plot: invalid UTF-8 codepoint");
            auto glyph = FT_Get_Char_Index(font.face, code);
            if (!glyph) glyph = FT_Get_Char_Index(font.face, 0xFFFD);
            if (!glyph) glyph = FT_Get_Char_Index(font.face, '?');
            if (previous && glyph && FT_HAS_KERNING(font.face)) {
                FT_Vector delta{}; FT_Get_Kerning(font.face, previous, glyph, FT_KERNING_DEFAULT, &delta);
                cursor += delta.x / 64.0;
            }
            if (FT_Load_Glyph(font.face, glyph, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL))
                throw std::runtime_error("plot: cannot rasterize export glyph");
            const auto& bitmap = font.face->glyph->bitmap;
            if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY && bitmap.width)
                throw std::runtime_error("plot: unsupported export glyph format");
            for (unsigned y = 0; y < bitmap.rows; ++y) for (unsigned x = 0; x < bitmap.width; ++x) {
                const auto row = bitmap.pitch >= 0 ? y : bitmap.rows - 1 - y;
                auto color = text.color;
                color[3] *= bitmap.buffer[row * std::abs(bitmap.pitch) + x] / 255.f;
                const double px = std::floor(cursor) + font.face->glyph->bitmap_left + x;
                const double py = text.position.y - font.face->glyph->bitmap_top + y;
                if (px >= 0 && py >= 0 && px < width && py < height) blend(static_cast<int>(px), static_cast<int>(py), color);
            }
            cursor += font.face->glyph->advance.x / 64.0; previous = glyph;
        }
    }
    writePng(filename, width, height, pixels, dpi);
}
} // namespace modules::plot
