import { Mutex } from 'async-mutex';
import { BoardNode, System } from './board_node';
import * as vscode from 'vscode';

const STORAGE_PATH = "WIRELESS_UPLOADER_BOARD_STORAGE";

export class BoardRepository {
    readonly #context: vscode.ExtensionContext;
    static readonly #mutex: Mutex = new Mutex();

    constructor(context: vscode.ExtensionContext) {
        this.#context = context;
    }

    async getBoards(): Promise<BoardNode[]> {
        const release = await BoardRepository.#mutex.acquire();
        try {
            let systems = this.#context.globalState.get<System[]>(STORAGE_PATH);
            systems = systems ? systems : [];

            return systems;
        } finally {
            release();
        }
    }

    async addSystem(system: System): Promise<boolean> {
        const release = await BoardRepository.#mutex.acquire();
        try {
            let systems = this.#context.globalState.get<System[]>(STORAGE_PATH);
            systems = systems ? systems : [];

            for (let s of systems) {
                if (s.name === system.name) {
                    return false;
                }
            }

            systems.push(system);

            await this.#context.globalState.update(STORAGE_PATH, systems);

            return true;
        } finally {
            release();
        }
    }

    async removeSystem(name: string): Promise<boolean> {
        const release = await BoardRepository.#mutex.acquire();
        try {
            let systems = this.#context.globalState.get<System[]>(STORAGE_PATH);
            systems = systems ? systems : [];

            for (let i = 0; i < systems.length; i++) {
                if (systems[i].name === name) {
                    systems.splice(i, 1);

                    await this.#context.globalState.update(STORAGE_PATH, systems);

                    return true;
                }
            }

            return false;
        } finally {
            release();
        }
    }

    async modifySystem(name: string, newData: System): Promise<ModifyResult> {
        const release = await BoardRepository.#mutex.acquire();
        try {
            let systems = this.#context.globalState.get<System[]>(STORAGE_PATH);
            systems = systems ? systems : [];

            if (name !== newData.name) {
                for (let s of systems) {
                    if (s.name === newData.name) {
                        return ModifyResult.NewNameAlreadyTaken;
                    }
                }
            }

            for (let i = 0; i < systems.length; i++) {
                if (systems[i].name === name) {
                    systems[i] = newData;

                    await this.#context.globalState.update(STORAGE_PATH, systems);

                    return ModifyResult.Success;
                }
            }

            return ModifyResult.SystemDoesNotExist;
        } finally {
            release();
        }
    }

}

enum ModifyResult {
    Success,
    SystemDoesNotExist,
    NewNameAlreadyTaken
}