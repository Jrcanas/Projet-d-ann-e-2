#pragma once

enum class Tools {NONE, PIXEL_BRUSH, OBJECT_BRUSH, ERASER, SELECTION, DECALAGE, AUTOFILL};


/**
 * Tracks and manages the currently active editing tool.
 * Acts as a central source of truth for tool state,
 * allowing different systems to query which tool is selected.
 */
class ToolManager {

public:
    ToolManager();

    void setTool(Tools tool);
    Tools getCurrentTool();

private:
    Tools _currentTool;

};