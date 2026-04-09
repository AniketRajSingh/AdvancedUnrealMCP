# UnrealMCP Advanced (with Autonomix Integration)

A unified, AI-driven "Mega-Plugin" for Unreal Engine 5.5/5.6+ that exposes real-time project modification, actor manipulation, live physics toggling, and **Autonomix T3D Blueprint Injection** directly to Model Context Protocol (MCP) clients (like Gemini CLI).

This allows an AI Agent (like Gemini) to autonomously build levels, spawn actors, modify physics, and write complex Blueprint Event Graphs directly inside a running Unreal Editor without manual user clicking.

---

## 🛠️ Installation (For Humans)

1. **Install the Unreal Plugin:**
   Copy the `UnrealMCP` folder from this repository into your Unreal Project's `Plugins` directory. 
   *(e.g., `Documents/Unreal Projects/MyGame/Plugins/UnrealMCP`)*

2. **Enable Required Plugins:**
   Open your project's `.uproject` file in a text editor and ensure the following plugins are enabled in the `"Plugins"` array:
   ```json
   { "Name": "UnrealMCP", "Enabled": true },
   { "Name": "PythonScriptPlugin", "Enabled": true },
   { "Name": "EnhancedInput", "Enabled": true },
   { "Name": "DataValidation", "Enabled": true }
   ```

3. **Compile the C++ Modules:**
   Open your project in the Unreal Editor. If a popup says *"The following modules are missing or built with a different engine version... Would you like to rebuild them now?"*, click **YES**. 
   *(This compiles the C++ bridge and the Autonomix core for your specific engine version).*

---

## 🤖 Setup (For Gemini AI / Agents)

For another AI Agent (like a Gemini CLI on a different PC) to understand how to use this bridge, you must provide it with the **Skill File**.

1. **Install Python Dependencies:**
   Ensure you have `uv` installed (`pip install uv`) for fast dependency management.

2. **Install the Gemini Skill:**
   Copy the `unreal-mcp-skill.md` file from this repository into your Gemini Skills folder:
   * **Windows:** `C:\Users\<YourUser>\.gemini\skills\unreal-mcp\SKILL.md`
   * **Mac/Linux:** `~/.gemini/skills/unreal-mcp/SKILL.md`

   *This Skill file acts as the "Instruction Manual" for the AI. It teaches the Agent what tools are available (TCP vs MCP modes), what port the engine is listening on (55557), and the strict Base64 encoding required to bypass Windows PowerShell quoting issues.*

3. **Start Modding!**
   Ask your AI Agent to `activate the unreal-mcp skill`. Once activated, simply tell the AI: *"List the actors in my open Unreal level"* or *"Spawn a cube and enable physics on it."*

---

## 🚀 Key Capabilities

* **TCP Low-Level Mode (Port 55557):** Instant, live-level manipulation. The AI can `spawn_actor`, `delete_actor`, `set_actor_transform`, and `set_actor_physics` while the game is running.
* **MCP High-Level Mode:** The AI can `create_level`, build towns, construct stadiums, and manage project folders.
* **Autonomix T3D Injection:** The AI can generate raw Unreal text formats (T3D) to inject entire Blueprint node graphs, Material graphs, and UI Widgets without visual interaction.
