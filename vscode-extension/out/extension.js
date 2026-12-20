"use strict";
var __createBinding = (this && this.__createBinding) || (Object.create ? (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    var desc = Object.getOwnPropertyDescriptor(m, k);
    if (!desc || ("get" in desc ? !m.__esModule : desc.writable || desc.configurable)) {
      desc = { enumerable: true, get: function() { return m[k]; } };
    }
    Object.defineProperty(o, k2, desc);
}) : (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    o[k2] = m[k];
}));
var __setModuleDefault = (this && this.__setModuleDefault) || (Object.create ? (function(o, v) {
    Object.defineProperty(o, "default", { enumerable: true, value: v });
}) : function(o, v) {
    o["default"] = v;
});
var __importStar = (this && this.__importStar) || function (mod) {
    if (mod && mod.__esModule) return mod;
    var result = {};
    if (mod != null) for (var k in mod) if (k !== "default" && Object.prototype.hasOwnProperty.call(mod, k)) __createBinding(result, mod, k);
    __setModuleDefault(result, mod);
    return result;
};
Object.defineProperty(exports, "__esModule", { value: true });
exports.deactivate = exports.activate = void 0;
const vscode = __importStar(require("vscode"));
const path = __importStar(require("path"));
const child_process_1 = require("child_process");
// Create an output channel for logging
const outputChannel = vscode.window.createOutputChannel('PJ64 Debugger');
function activate(context) {
    outputChannel.appendLine('[ACTIVATE] PJ64 Debugger extension activated');
    outputChannel.show();
    context.subscriptions.push(outputChannel);
    // Register the debug adapter factory
    const factory = new PJ64DebugAdapterDescriptorFactory(outputChannel);
    context.subscriptions.push(vscode.debug.registerDebugAdapterDescriptorFactory('pj64', factory));
    // Add manual command to test DAP
    context.subscriptions.push(vscode.commands.registerCommand('pj64.testDebugger', async () => {
        outputChannel.appendLine('[TEST] Testing DAP...');
        try {
            const descriptor = factory.createDebugAdapterDescriptor({ name: 'test', type: 'pj64', request: 'launch' }, undefined);
            outputChannel.appendLine(`[TEST] Descriptor: ${JSON.stringify(descriptor)}`);
        }
        catch (e) {
            outputChannel.appendLine(`[TEST] Error: ${e}`);
        }
    }));
    // Add command to start emulator
    context.subscriptions.push(vscode.commands.registerCommand('pj64.startEmulator', async () => {
        outputChannel.appendLine('[COMMAND] Start emulator called');
        const workspaceFolder = vscode.workspace.workspaceFolders?.[0];
        if (!workspaceFolder) {
            vscode.window.showErrorMessage('No workspace folder open');
            outputChannel.appendLine('[ERROR] No workspace folder');
            return;
        }
        const scriptPath = path.join(workspaceFolder.uri.fsPath, 'start-emulator.sh');
        vscode.window.showInformationMessage('Starting PJ64 emulator...');
        outputChannel.appendLine(`[COMMAND] Executing: ${scriptPath}`);
        (0, child_process_1.exec)(scriptPath, { shell: '/bin/bash' }, (error, stdout, stderr) => {
            if (error) {
                outputChannel.appendLine(`[ERROR] ${error.message}`);
                outputChannel.appendLine(`[STDERR] ${stderr}`);
                vscode.window.showErrorMessage(`Failed to start emulator: ${error.message}`);
                return;
            }
            outputChannel.appendLine(`[STDOUT] ${stdout}`);
            vscode.window.showInformationMessage('✅ PJ64 started! Now click Play to debug.');
        });
    }));
    outputChannel.appendLine('[ACTIVATE] Ready to debug. Use "PJ64: Test Debugger" command to test.');
}
exports.activate = activate;
function deactivate() {
    outputChannel.appendLine('[DEACTIVATE] Extension deactivated');
}
exports.deactivate = deactivate;
class PJ64DebugAdapterDescriptorFactory {
    constructor(outputChannel) {
        this.outputChannel = outputChannel;
    }
    createDebugAdapterDescriptor(session, executable) {
        this.outputChannel.appendLine(`[FACTORY] createDebugAdapterDescriptor called`);
        this.outputChannel.appendLine(`[FACTORY] Session: ${session.name} (type: ${session.type})`);
        const workspaceFolder = vscode.workspace.workspaceFolders?.[0];
        if (!workspaceFolder) {
            this.outputChannel.appendLine('[FACTORY] ERROR: No workspace folder');
            throw new Error('No workspace folder open');
        }
        const dapPath = path.join(workspaceFolder.uri.fsPath, 'pj64-dap.py');
        this.outputChannel.appendLine(`[FACTORY] DAP path: ${dapPath}`);
        // Verify file exists
        const fs = require('fs');
        if (!fs.existsSync(dapPath)) {
            this.outputChannel.appendLine(`[FACTORY] ERROR: DAP not found at ${dapPath}`);
            throw new Error(`DAP not found: ${dapPath}`);
        }
        this.outputChannel.appendLine(`[FACTORY] File exists`);
        this.outputChannel.appendLine(`[FACTORY] Launching: python3 ${dapPath}`);
        try {
            const descriptor = new vscode.DebugAdapterExecutable('python3', [dapPath]);
            this.outputChannel.appendLine('[FACTORY] DebugAdapterExecutable created successfully');
            return descriptor;
        }
        catch (e) {
            this.outputChannel.appendLine(`[FACTORY] ERROR creating descriptor: ${e}`);
            throw e;
        }
    }
}
