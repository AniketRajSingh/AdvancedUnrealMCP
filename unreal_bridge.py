
import socket
import json
import sys
import asyncio
import base64
import os
import subprocess
from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

# Configuration
UNREAL_HOST = "127.0.0.1"
UNREAL_PORT = 55557
# Dynamically find the Python directory relative to this script
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PYTHON_DIR = os.path.join(SCRIPT_DIR, "Python")

def find_uv():
    """Try to find the uv executable."""
    try:
        subprocess.check_call(["uv", "--version"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return "uv"
    except:
        win_path = os.path.expandvars(r"%USERPROFILE%\.local\bin\uv.exe")
        if os.path.exists(win_path):
            return win_path
    return "uv"

def get_active_project_content_dir():
    """
    Tries to find the Content directory of the currently active project.
    Falls back to a default if not found.
    """
    # 1. Check if we're inside a project already
    current = os.getcwd()
    while current != os.path.dirname(current):
        content_path = os.path.join(current, "Content")
        if os.path.exists(content_path) and any(f.endswith(".uproject") for f in os.listdir(current)):
            return content_path
        current = os.path.dirname(current)
    
    # 2. Search common project locations (Simplified for this script)
    user_docs = os.path.expanduser("~/Documents/Unreal Projects")
    if os.path.exists(user_docs):
        projects = []
        for d in os.listdir(user_docs):
            p_dir = os.path.join(user_docs, d)
            if os.path.isdir(p_dir):
                uproj = [f for f in os.listdir(p_dir) if f.endswith(".uproject")]
                if uproj:
                    projects.append((os.path.getmtime(os.path.join(p_dir, uproj[0])), p_dir))
        if projects:
            latest_project = sorted(projects, key=lambda x: x[0], reverse=True)[0][1]
            return os.path.join(latest_project, "Content")
            
    return None

async def call_mcp_tool(tool_name, tool_args):
    # If the tool is for file system operations, we handle it locally if not in MCP
    if tool_name == "create_folder":
        content_dir = get_active_project_content_dir()
        if not content_dir: return {"status": "error", "message": "Could not find active project Content dir"}
        target = os.path.join(content_dir, tool_args.get("path", ""))
        os.makedirs(target, exist_ok=True)
        return {"status": "success", "path": target}
    
    if tool_name == "create_level":
        content_dir = get_active_project_content_dir()
        if not content_dir: return {"status": "error", "message": "Could not find active project Content dir"}
        folder = os.path.join(content_dir, tool_args.get("folder", ""))
        os.makedirs(folder, exist_ok=True)
        level_path = os.path.join(folder, tool_args.get("name") + ".umap")
        with open(level_path, "w") as f: pass # Create empty file
        return {"status": "success", "file": level_path}

    uv_path = find_uv()
    server_params = StdioServerParameters(
        command=uv_path,
        args=["--directory", PYTHON_DIR, "run", "unreal_mcp_server_advanced.py"],
        env=None
    )
    
    try:
        async with stdio_client(server_params) as (read, write):
            async with ClientSession(read, write) as session:
                await session.initialize()
                result = await session.call_tool(tool_name, tool_args)
                if result.content:
                    return json.loads(result.content[0].text)
                return {"status": "success"}
    except Exception as e:
        return {"status": "error", "message": str(e)}

def send_low_level(command, params):
    payload = {"type": command, "params": params or {}}
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            s.settimeout(5.0)
            s.connect((UNREAL_HOST, UNREAL_PORT))
            s.sendall(json.dumps(payload).encode('utf-8'))
            s.setblocking(False)
            import time
            start_time = time.time()
            data = b""
            while time.time() - start_time < 2.0:
                try:
                    chunk = s.recv(4096)
                    if not chunk: break
                    data += chunk
                except: time.sleep(0.1)
            return json.loads(data.decode('utf-8')) if data else {"status": "success"}
    except Exception as e:
        return {"status": "error", "message": str(e)}

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python unreal_bridge.py <mode: mcp|tcp> <command> [base64_json_args]")
        sys.exit(1)
        
    mode, cmd = sys.argv[1].lower(), sys.argv[2]
    
    try:
        if len(sys.argv) > 3:
            # Decode the base64 string
            decoded_bytes = base64.b64decode(sys.argv[3])
            decoded_str = decoded_bytes.decode('utf-8')
            args = json.loads(decoded_str)
        else:
            args = {}
    except Exception as e:
        print(f"Error decoding/parsing JSON: {e}")
        if len(sys.argv) > 3:
            print(f"Raw input was: {sys.argv[3]}")
        sys.exit(1)

    if mode == "mcp":
        loop = asyncio.get_event_loop()
        print(json.dumps(loop.run_until_complete(call_mcp_tool(cmd, args))))
    else:
        print(json.dumps(send_low_level(cmd, args)))
