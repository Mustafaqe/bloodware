# Editor support

The two syntax extensions are from [anomalyco/blood v0.0.26](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/editors) under their included MIT license. Zed builds the pinned Tree-sitter grammar on installation. Both editors can use the project tasks without installing a grammar.

## VS Code

Run `./tools/install-vscode.sh` from this checkout with Node, npm and the VS Code CLI installed. Reload the editor window. Open the repository folder, edit `app/main.blood` and press Ctrl+Shift+B to build. Use **Tasks → Run Task** to flash or monitor. Type `bw` and request completions for project snippets.

## Zed

On Linux, run `./tools/install-zed.sh` from the repository and restart Zed. This builds the pinned parser with Clang and LLD and checks its ABI with Node. For the official dev-extension route, run **zed: install dev extension** from the command palette and choose `editors/zed`. Then run **task: spawn** and search for Bloodware. Use **task: rerun** for the last task. The Zed extension supplies syntax, brackets and outline. Use the Check task for compiler diagnostics.

Save your files before running tasks. Stop the USB monitor with Ctrl+C before flashing.
