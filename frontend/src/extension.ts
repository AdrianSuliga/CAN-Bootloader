// The module 'vscode' contains the VS Code extensibility API
// Import the module and reference it with the alias vscode in your code below
import * as vscode from 'vscode';
import { BoardNode, isSystem, isBoard } from './model/board_node';
import { BoardTreeProvider } from './views/board_view';
import { parseDBC } from './model/dbc_parser';
import { upload } from './commands/upload';
import { BoardRepository } from './model/board_repository';

// This method is called when your extension is activated
// Your extension is activated the very first time the command is executed
export function activate(context: vscode.ExtensionContext) {

	// Use the console to output diagnostic information (console.log) and errors (console.error)
	// This line of code will only be executed once when your extension is activated
	console.log('Congratulations, your extension "wireless-uploader" is now active!');

	const boardRepository = new BoardRepository(context);

	const boardViewProvider = new BoardTreeProvider(boardRepository);

	const treeView = vscode.window.createTreeView(
		"wirelessUploaderBoardView",
		{
			treeDataProvider: boardViewProvider
		}
	);

	context.subscriptions.push(treeView);

	const debug = vscode.commands.registerCommand(
		'wirelessUploader.debug',
		async () => {
			const file = await vscode.window.showOpenDialog({
				canSelectFiles: true,
				canSelectFolders: false,
				canSelectMany: false
			});

			if (!file?.[0]) { return; }

			let boards = await parseDBC(file[0].fsPath, "_BOOTLOADER_CTRL", "_BOOTLOADER_FIRMWARE");
			console.log(boards);
		}
	);

	const uploadCommand = vscode.commands.registerCommand(
		'wirelessUploader.uploadToBoard',
		async (element: BoardNode) => {
			let system = await boardViewProvider.getParent(element);
			if (!isBoard(element)) { return; }
			if (!isSystem(system)) { return; }

			await upload(
				system.mqttBroker,
				system.mqttPort,
				system.mqttUploadTopic,
				system.mqttDebugTopic,
				element.name,
				element.controlId,
				element.firmwareId,
				context
			);
		}
	);

	const deleteSystemCommand = vscode.commands.registerCommand(
		'wirelessUploader.removeSystem',
		async (element: BoardNode) => {
			if (!isSystem(element)) { return; }

			const check = await vscode.window.showQuickPick(
				["YES", "NO"],
				{
					canPickMany: false,
					placeHolder: "Are you sure you want to delete system [" + element.name + "]?"
				}
			);

			if (check !== "YES") {
				return;
			}
			const result = await boardRepository.removeSystem(element.name);
			boardViewProvider.refresh();
		}
	);

	const addSystemCommand = vscode.commands.registerCommand(
		'wirelessUploader.addSystem',
		async () => {
			const result = await boardRepository.addSystem(
				{
					type: "system",
					name: "Test System 1",
					children: [
						{
							type: "board",
							name: "Nucleo",
							controlId: 1024,
							firmwareId: 1025
						}
					],
					mqttBroker: "broker.hivemq.com",
					mqttPort: 1883,
					mqttUploadTopic: "system/gateway_board/subscribe/new_app",
					mqttDebugTopic: "system/gateway_board/publish/state"
				}
			);
			if (!result) {
				vscode.window.showErrorMessage("Board by that name already exists");
			}
			boardViewProvider.refresh();
		}
	);


}

// This method is called when your extension is deactivated
export function deactivate() { }
