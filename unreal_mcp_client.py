
import asyncio
import sys
import json
from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

async def run_tool(tool_name, tool_args):
    server_params = StdioServerParameters(
        command="C:\\Users\\student\\.local\\bin\\uv.exe",
        args=[
            "--directory", "C:\\Users\\student\\Downloads\\unreal-engine-mcp\\Python",
            "run", "unreal_mcp_server_advanced.py"
        ],
        env=None
    )
    
    async with stdio_client(server_params) as (read, write):
        async with ClientSession(read, write) as session:
            await session.initialize()
            result = await session.call_tool(tool_name, tool_args)
            return result

import base64

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python unreal_mcp_client.py <tool_name> <base64_json_args>")
        sys.exit(1)
        
    tool_name = sys.argv[1]
    try:
        if len(sys.argv) > 2:
            json_data = base64.b64decode(sys.argv[2]).decode('utf-8')
            tool_args = json.loads(json_data)
        else:
            tool_args = {}
    except Exception as e:
        print(f"Error decoding/parsing JSON: {e}")
        sys.exit(1)
    
    loop = asyncio.get_event_loop()
    result = loop.run_until_complete(run_tool(tool_name, tool_args))
    print(result.content[0].text if result.content else "No content")
