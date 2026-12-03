import * as vscode from 'vscode';
import { BoardNode } from '../model/board_node';
import { BoardRepository } from '../model/board_repository';


export class BoardTreeProvider implements vscode.TreeDataProvider<BoardNode> {
    readonly #boardRepository: BoardRepository;
    readonly #parentMap = new Map<BoardNode, BoardNode>();

    constructor(boardRepository: BoardRepository) {
        this.#boardRepository = boardRepository;
    }

    getTreeItem(element: BoardNode): BoardTreeItem {
        return new BoardTreeItem(element);
    }

    getChildren(element?: BoardNode): vscode.ProviderResult<BoardNode[]> {
        if (!element) {
            return this.#boardRepository.getBoards();
        }

        switch (element.type) {
            case "system":
                for (let child of element.children) {
                    this.#parentMap.set(child, element);
                }
                return element.children;
            case "board":
                return [];
        }
    }

    getParent(element: BoardNode): vscode.ProviderResult<BoardNode> {
        return this.#parentMap.get(element);
    }

    #_onDidChangeTreeData = new vscode.EventEmitter<BoardNode | undefined | null | void>();
    readonly onDidChangeTreeData = this.#_onDidChangeTreeData.event;

    refresh(): void {
        this.#_onDidChangeTreeData.fire();
    }
}

class BoardTreeItem extends vscode.TreeItem {
    constructor(public node: BoardNode) {
        super(
            node.name,
            getCollapsibleState(node)
        );
        this.contextValue = node.type;
        this.iconPath = getIcon(node);
    }
}

function getCollapsibleState(node: BoardNode): vscode.TreeItemCollapsibleState {
    if (node.type === "system") {
        return vscode.TreeItemCollapsibleState.Collapsed;
    }
    return vscode.TreeItemCollapsibleState.None;
}

function getIcon(node: BoardNode): vscode.ThemeIcon {
    switch (node.type) {
        case "system":
            return new vscode.ThemeIcon("package");
        case "board":
            return new vscode.ThemeIcon("circuit-board");
    }
}