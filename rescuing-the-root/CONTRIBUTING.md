# Contribution and release workflow

## First source import (Windows PowerShell)

```powershell
git clone https://github.com/RandoSY/bargain-bin-robotics.git
cd bargain-bin-robotics
git switch -c rescuing-root/studio-import
```

Extract the reviewed ZIP elsewhere and copy the contents of its atlas-robotics-ide folder into rescuing-the-root/studio/, replacing the marker README. Preserve hidden files, including .agent. Do not copy .git, caches, credentials or machine-specific settings.

```powershell
cd rescuing-the-root/studio
python -m unittest discover -s tests -v
python launch.py --no-browser
```

Check the printed loopback URL, then Ctrl+C. Run the imported package's JavaScript tests and browser acceptance checklist. Test two simultaneous launchers on Windows and record results. Return to the repository root:

```powershell
git add rescuing-the-root/studio
git diff --cached --stat
git commit -m "Import reviewed ATLAS Robotics Studio source"
git push -u origin rescuing-root/studio-import
```

Open a pull request targeting main. Review actual source, license, provenance, tests and hardware evidence before merging. Do not force-push or automatically publish releases.

## Release gates

- Owner chooses software license and reviews third-party dependencies before public source import.
- Windows collision and proxy tests and browser acceptance documented.
- Simulated data distinguished from physical measurements; unsupported capabilities explicit.
- Bounded physical trials verify stop/disconnect behavior before hardware compatibility claims.
- Preserve architecture, API, changelog, tests and Codex/Claude/Gemini/Antigravity instructions.
- After approval, create a project-specific version tag, ZIP, SHA-256 and release notes; update exhibit link.

The public exhibit is maintained separately in RandoSY/project-atlas, atlas-web-preview branch.
