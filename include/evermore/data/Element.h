#pragma once

#include <array>
#include <stdexcept>

enum class Element
{
    None,
    Sun,
    Moon,
    Star,
    Earth,
    Wind,
    Dark,
    Water,
    Frost,
    Light,
    Lightning,
};

constexpr int elementCount = 10;

inline constexpr std::array<std::array<int, elementCount>, elementCount> elementResistanceTable{
    {{40, 0, 0, 0, -20, 0, -40, 20, 0, 0},
     {0, 40, -40, 0, 0, 20, 0, 0, -20, 0},
     {0, -40, 40, 0, 0, -20, 0, 0, 0, 20},
     {0, 0, 0, 40, 0, 0, 20, -40, 0, -20},
     {-20, 0, 0, 0, 40, 0, 0, 0, 20, -40},
     {0, 20, -20, 0, 0, 40, 0, 0, -40, 0},
     {-40, 0, 0, 20, 0, 0, 40, -20, 0, 0},
     {20, 0, 0, -40, 0, 0, -20, 40, 0, 0},
     {0, -20, 0, 0, 20, -40, 0, 0, 40, 0},
     {0, 0, 20, -20, -40, 0, 0, 0, 0, 40}}};

inline bool IsTypedElement(Element element)
{
    return element >= Element::Sun && element <= Element::Lightning;
}

inline int ToElementIndex(Element element)
{
    if (!IsTypedElement(element))
    {
        throw std::invalid_argument("Element must be between Sun and Lightning");
    }

    return static_cast<int>(element) - 1;
}