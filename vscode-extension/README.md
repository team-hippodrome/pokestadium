# VS Code Extension Setup

This is a minimal VS Code Extension that registers the "pj64" debugger type.

## Installation

### 1. Build the extension
```bash
cd vscode-extension
npm install
npm run compile
```

### 2. Install to VS Code
Two options:

**Option A: Development mode (easiest)**
- Press `Ctrl+Shift+D` in VS Code
- Click "Run and Debug"
- Select "Extension" launch config
- This opens a new VS Code window with the extension loaded

**Option B: Install manually**
```bash
# Package the extension
npm install -g vsce
vsce package

# Install it
code --install-extension pj64-debugger-1.0.0.vsix
```

## Usage

Once the extension is installed:

1. **Press F5** in VS Code
2. Select **"PJ64 Pokémon Stadium"** from the dropdown
3. Click **Play** button
4. The debug server starts automatically
5. Use debugger controls to step/continue

## Debugging the Extension

The extension runs in its own process and launches `pj64-debug-server.py` as the debug adapter.

Flow:
```
VS Code Debugger UI
        ↓
Extension (registers "pj64" type)
        ↓
pj64-debug-server.py (DAP server)
        ↓
PJ64 on port 9123 (JSON-RPC)
```

## Troubleshooting

If you get "Cannot find module", run:
```bash
cd vscode-extension
npm install
npm run compile
```

If VS Code doesn't recognize the extension:
- Restart VS Code completely
- Try running from command line: `code`
