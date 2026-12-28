#include <flappy/PixelFont.hpp>

#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>

namespace
{
    // Every string is seven rows of five pixels, arranged top to bottom.
    // A one enables a pixel; a zero leaves it transparent.
    std::string_view getGlyph(char character)
    {
        switch (character)
        {
            case 'A':
                return "01110" "10001" "10001" "11111" "10001" "10001" "10001";
            case 'B':
                return "11110" "10001" "10001" "11110" "10001" "10001" "11110";
            case 'C':
                return "01111" "10000" "10000" "10000" "10000" "10000" "01111";
            case 'D':
                return "11110" "10001" "10001" "10001" "10001" "10001" "11110";
            case 'E':
                return "11111" "10000" "10000" "11110" "10000" "10000" "11111";
            case 'F':
                return "11111" "10000" "10000" "11110" "10000" "10000" "10000";
            case 'G':
                return "01111" "10000" "10000" "10111" "10001" "10001" "01111";
            case 'H':
                return "10001" "10001" "10001" "11111" "10001" "10001" "10001";
            case 'I':
                return "11111" "00100" "00100" "00100" "00100" "00100" "11111";
            case 'J':
                return "00111" "00010" "00010" "00010" "10010" "10010" "01100";
            case 'K':
                return "10001" "10010" "10100" "11000" "10100" "10010" "10001";
            case 'L':
                return "10000" "10000" "10000" "10000" "10000" "10000" "11111";
            case 'M':
                return "10001" "11011" "10101" "10101" "10001" "10001" "10001";
            case 'N':
                return "10001" "11001" "10101" "10011" "10001" "10001" "10001";
            case 'O':
                return "01110" "10001" "10001" "10001" "10001" "10001" "01110";
            case 'P':
                return "11110" "10001" "10001" "11110" "10000" "10000" "10000";
            case 'Q':
                return "01110" "10001" "10001" "10001" "10101" "10010" "01101";
            case 'R':
                return "11110" "10001" "10001" "11110" "10100" "10010" "10001";
            case 'S':
                return "01111" "10000" "10000" "01110" "00001" "00001" "11110";
            case 'T':
                return "11111" "00100" "00100" "00100" "00100" "00100" "00100";
            case 'U':
                return "10001" "10001" "10001" "10001" "10001" "10001" "01110";
            case 'V':
                return "10001" "10001" "10001" "10001" "10001" "01010" "00100";
            case 'W':
                return "10001" "10001" "10001" "10101" "10101" "11011" "10001";
            case 'X':
                return "10001" "10001" "01010" "00100" "01010" "10001" "10001";
            case 'Y':
                return "10001" "10001" "01010" "00100" "00100" "00100" "00100";
            case 'Z':
                return "11111" "00001" "00010" "00100" "01000" "10000" "11111";
            case '0':
                return "01110" "10001" "10011" "10101" "11001" "10001" "01110";
            case '1':
                return "00100" "01100" "00100" "00100" "00100" "00100" "01110";
            case '2':
                return "01110" "10001" "00001" "00010" "00100" "01000" "11111";
            case '3':
                return "11110" "00001" "00001" "01110" "00001" "00001" "11110";
            case '4':
                return "00010" "00110" "01010" "10010" "11111" "00010" "00010";
            case '5':
                return "11111" "10000" "10000" "11110" "00001" "00001" "11110";
            case '6':
                return "01110" "10000" "10000" "11110" "10001" "10001" "01110";
            case '7':
                return "11111" "00001" "00010" "00100" "01000" "01000" "01000";
            case '8':
                return "01110" "10001" "10001" "01110" "10001" "10001" "01110";
            case '9':
                return "01110" "10001" "10001" "01111" "00001" "00001" "01110";
            case '/':
                return "00001" "00001" "00010" "00100" "01000" "10000" "10000";
            case '-':
                return "00000" "00000" "00000" "11111" "00000" "00000" "00000";
            case ':':
                return "00000" "00100" "00100" "00000" "00100" "00100" "00000";
            default:
                return "00000" "00000" "00000" "00000" "00000" "00000" "00000";
        }
    }

    void appendVertex(sf::VertexArray& vertices, float x, float y, sf::Color color)
    {
        sf::Vertex vertex;
        vertex.position = sf::Vector2f(x, y);
        vertex.color = color;

        vertices.append(vertex);
    }

    void appendPixel(sf::VertexArray& vertices, float x, float y, float size, sf::Color color)
    {
        // Two triangles form one square. No external font texture is needed.
        appendVertex(vertices, x, y, color);
        appendVertex(vertices, x + size, y, color);
        appendVertex(vertices, x + size, y + size, color);

        appendVertex(vertices, x, y, color);
        appendVertex(vertices, x + size, y + size, color);
        appendVertex(vertices, x, y + size, color);
    }
}

namespace flappy
{
    float textWidth(std::string_view text, float scale)
    {
        if (text.empty())
        {
            return 0.0f;
        }

        return (static_cast<float>(text.size()) * 6.0f - 1.0f) * scale;
    }

    void drawText(sf::RenderTarget& target, std::string_view text,
            float x, float y, float scale, sf::Color color)
    {
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);

        for (char character : text)
        {
            const std::string_view glyph = getGlyph(character);

            for (std::size_t row = 0; row < 7; ++row)
            {
                for (std::size_t column = 0; column < 5; ++column)
                {
                    if (glyph[row * 5 + column] == '1')
                    {
                        appendPixel(vertices, x + static_cast<float>(column) *
                                scale, y + static_cast<float>(row) * scale, scale, color);
                    }
                }
            }

            x += 6.0f * scale;
        }

        // Batch all glyphs into one draw call.
        target.draw(vertices);
    }

    void drawCenteredText(sf::RenderTarget& target, std::string_view text,
            float centerX, float y, float scale, sf::Color color)
    {
        drawText(target, text, centerX - textWidth(text, scale) / 2.0f, y, scale, color);
    }
}
