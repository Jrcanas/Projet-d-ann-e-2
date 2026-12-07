#include "ToolManager.hpp"

#include <iostream>

ToolManager::ToolManager() : _currentTool(Tools::NONE) {}

void ToolManager::setTool(Tools tool) {
    _currentTool = tool;
    switch (_currentTool) {
        case Tools::NONE:         std::cout << "NONE active" << std::endl; break;
        case Tools::SELECTION:    std::cout << "SELECTION active" << std::endl; break;
        case Tools::PIXEL_BRUSH:  std::cout << "PIXEL_BRUSH active" << std::endl; break;
        case Tools::OBJECT_BRUSH: std::cout << "OBJECT_BRUSH active" << std::endl; break;
        case Tools::ERASER:       std::cout << "ERASER active" << std::endl; break;
        case Tools::DECALAGE:     std::cout << "DECALAGE active" << std::endl; break;
        case Tools::AUTOFILL:     std::cout << "AUTOFILL active" << std::endl; break;
        default:                  std::cout << "UNKNOWN active" << std::endl; break;
    }
}

Tools ToolManager::getCurrentTool() {
    return _currentTool;
}