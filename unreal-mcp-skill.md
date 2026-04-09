---
name: unreal-mcp
description: "Expert agent for Unreal Engine 5.5+. Autodetects projects, creates levels natively, builds complex structures, controls live actor physics, and features Autonomix for autonomous T3D Blueprint Injection and AI execution."
---

# Unreal Engine MCP Expert Skill

This skill transforms Gemini CLI into a project-aware Unreal Engine developer. It bypasses external clients to speak directly to your running Editor.

## 🚀 Key Capabilities

1.  **Project Auto-Detection:** Automatically finds your active project's Content/ folder. No path configuration needed.
2.  **Native Level Creation:** Creates properly registered .umap assets through the Engine's internal API.
3.  **Live Physics Control:** Toggles SimulatePhysics on any actor in your current scene in real-time.
4.  **Procedural World Building:** Constructs smooth amphitheaters, houses, and stadiums with perfectly aligned geometry.
5.  **Autonomix AI Agent Integration:** Includes Autonomix core capabilities for **T3D Blueprint Injection**. It can autonomously build and inject complete Event Graphs, Material Graphs, and UI Widgets without manual visual wiring.

## 🌉 Unified Bridge: unreal_bridge.py

The core logic resides in scripts/unreal_bridge.py. It supports two modes:

### 1. High-Level Mode (mcp)
Speaks to the Python MCP server for complex procedural generation.
- **Tools:** construct_house, create_town, create_pyramid, create_folder.
- **Project Ops:** create_level (Uses Python API for registration).

### 2. Low-Level Mode (	cp)
Speaks directly to the C++ plugin for engine-level manipulation.
- **Tools:** spawn_actor, set_actor_transform, get_actors_in_level, delete_actor, set_actor_physics.

## 🛠️ Workflow for the Agent

1.  **Always use PowerShell** to encode JSON parameters to Base64 before calling the bridge.
2.  **Prefer mcp mode** for world construction and project structure.
3.  **Prefer 	cp mode** for real-time actor manipulation (moving, deleting, physics).
4.  **Use Autonomix Tools** when deep execution, Blueprint generation, or project management is required.

### Example: Creating a Game Level
`powershell
$json = '{"name": "ArenaLevel", "folder": "Maps"}'
$b64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($json))
python scripts/unreal_bridge.py mcp create_level $b64
`

### Example: Enabling Physics on a Puck
`powershell
$json = '{"name": "HockeyPuck", "simulate": true}'
$b64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($json))
python scripts/unreal_bridge.py tcp set_actor_physics $b64
`

## 📋 Requirements
- **Unreal Engine 5.5/5.6+** with the **UnrealMCPAdvanced** plugin (now bundled with Autonomix modules).
- **uv** installed for Python dependency management.
- **Port 55557** must be active in the Editor.
