# Setup on Windows (PowerShell)

## 1. Install the tools
Run each line, then **close and reopen PowerShell** so the new commands are found.

```powershell
winget install -e --id Git.Git
winget install -e --id Kitware.CMake
winget install -e --id Microsoft.VisualStudioCode
winget install -e --id Microsoft.VisualStudio.BuildTools --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

The last one is the C++ compiler. It is large and asks for administrator rights.

```powershell
code --install-extension ms-vscode.cpptools
code --install-extension ms-vscode.cmake-tools
code --install-extension ms-azuretools.vscode-containers
git config --global user.name "Ruj9ine"
git config --global user.email "wakwaman@gmail.com"
```

## 2. Unpack the bundle
Put `logforge.bundle` in the folder where you keep projects, open PowerShell there, then:

```powershell
git clone logforge.bundle logforge
cd logforge
git remote remove origin    # "origin" currently points at the bundle file
git log --oneline
```

## 3. Build, test and run
```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
.\build\release\bin\logforge.exe stats examples\sample.log
.\build\release\bin\logforge.exe errors examples\sample.log
.\build\release\bin\logforge.exe search timeout -i examples\sample.log
```
The first configure downloads GoogleTest, so it needs internet.

In VS Code (`code .`): press Ctrl+Shift+P, run **CMake: Select Configure Preset**, pick
`debug` or `release`, then **CMake: Build**. Tests appear in the Testing panel. To debug, set a
breakpoint and use the debug button in the CMake panel with `logforge` as the launch target.
To pass arguments, add `"cmake.debugConfig": { "args": ["stats", "../../../examples/sample.log"] }`
to `.vscode/settings.json` and adjust the path if the file is not found.

## 4. Push to GitHub
1. Sign in at https://github.com as **Ruj9ine**.
2. Click **+**, then **New repository**. Name it `logforge` and choose **Private**.
3. Leave README, .gitignore and license **off**: the project already has history.
4. Then:

```powershell
git remote add origin https://github.com/Ruj9ine/logforge.git
git remote -v
git branch --show-current    # should print main
git push -u origin main
```
A browser window opens for sign-in (Git Credential Manager). Never paste a password into chat.

Verify: the two hashes below must match, and the **Actions** tab should show the CI run.
```powershell
git rev-parse HEAD
git ls-remote origin main
```
If your GitHub account keeps email addresses private and rejects the push, or you do not want
your email visible in history, see GitHub's *Settings, Emails* page before publishing.

## 5. Docker
```powershell
wsl --install                # administrator PowerShell; restart if asked
winget install -e --id Docker.DockerDesktop
```
Start Docker Desktop and wait until it reports that the engine is running. Then, in the project:

```powershell
docker build -t logforge .
docker run --rm logforge --version
docker run --rm -v "${PWD}/examples:/data:ro" logforge stats /data/sample.log
docker run --rm -v "${PWD}/examples:/data:ro" logforge errors /data
```
The build also runs the tests. `-v` shares a folder with the container, read-only here.
The container runs as an unprivileged user, so print results rather than using `--output`
into a mounted folder; redirect with `>` on your machine instead.

## Linux or WSL
```bash
sudo apt install g++ cmake git
cmake --preset release && cmake --build --preset release && ctest --preset release
./build/release/bin/logforge stats examples/sample.log
```

## Daily workflow
```powershell
git switch -c feat/my-change
# edit, then build and test
git add -A
git commit -m "feat: describe the change"
git push -u origin feat/my-change    # then open a pull request
```
