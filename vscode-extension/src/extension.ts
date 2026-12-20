import * as vscode from 'vscode';
import * as path from 'path';
import { exec } from 'child_process';

// Create an output channel for logging
const outputChannel = vscode.window.createOutputChannel('PJ64 Debugger');

export function activate(context: vscode.ExtensionContext) {
	outputChannel.appendLine('[ACTIVATE] PJ64 Debugger extension activated');
	outputChannel.show();
	
	context.subscriptions.push(outputChannel);
	
	// Register the debug adapter factory
	const factory = new PJ64DebugAdapterDescriptorFactory(outputChannel);
	context.subscriptions.push(
		vscode.debug.registerDebugAdapterDescriptorFactory('pj64', factory)
	);

	// Add manual command to test DAP
	context.subscriptions.push(
		vscode.commands.registerCommand('pj64.testDebugger', async () => {
			outputChannel.appendLine('[TEST] Testing DAP...');
			try {
				const descriptor = factory.createDebugAdapterDescriptor(
					{ name: 'test', type: 'pj64', request: 'launch' } as any,
					undefined
				);
				outputChannel.appendLine(`[TEST] Descriptor: ${JSON.stringify(descriptor)}`);
			} catch (e) {
				outputChannel.appendLine(`[TEST] Error: ${e}`);
			}
		})
	);

	// Add command to start emulator
	context.subscriptions.push(
		vscode.commands.registerCommand('pj64.startEmulator', async () => {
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

			exec(scriptPath, { shell: '/bin/bash' }, (error, stdout, stderr) => {
				if (error) {
					outputChannel.appendLine(`[ERROR] ${error.message}`);
					outputChannel.appendLine(`[STDERR] ${stderr}`);
					vscode.window.showErrorMessage(`Failed to start emulator: ${error.message}`);
					return;
				}
				outputChannel.appendLine(`[STDOUT] ${stdout}`);
				vscode.window.showInformationMessage('✅ PJ64 started! Now click Play to debug.');
			});
		})
	);

	outputChannel.appendLine('[ACTIVATE] Ready to debug. Use "PJ64: Test Debugger" command to test.');
}

export function deactivate() {
	outputChannel.appendLine('[DEACTIVATE] Extension deactivated');
}

class PJ64DebugAdapterDescriptorFactory implements vscode.DebugAdapterDescriptorFactory {
	constructor(private outputChannel: vscode.OutputChannel) {}

	createDebugAdapterDescriptor(
		session: vscode.DebugSession,
		executable: vscode.DebugAdapterExecutable | undefined
	): vscode.ProviderResult<vscode.DebugAdapterDescriptor> {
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
		} catch (e) {
			this.outputChannel.appendLine(`[FACTORY] ERROR creating descriptor: ${e}`);
			throw e;
		}
	}
}









