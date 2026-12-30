# Testing and shipping a Windows playtest

[Dead Weight CI](../.github/workflows/ci.yml) has two release paths. Both require the C++ combat tests and a successful launch of the **same Win64 Development ZIP** on a fresh GitHub-hosted Windows machine. The default configuration needs no Unreal installation on a GitHub runner.

| Event | Work performed | Can publish |
|---|---|---|
| Pull request targeting `main` | Compile and run the combat tests on hosted Windows with MSVC and C++20 | No |
| Push to `main`, default settings | Run the same tests | No |
| Manual dispatch on `main` with a draft and SHA-256 | Run the tests, verify the draft, unpack and smoke-test its ZIP on hosted Windows | Yes, after all checks pass |
| Push to `main` with the optional Unreal runner enabled | Run the tests, build and cook in UE 5.9, archive the game and smoke-test the ZIP on hosted Windows | Yes, after all checks pass |

## Publish a locally packaged build

Use this path for the public repository. Start with a clean copy of the precise commit at the tip of `main`. Package **Win64 Development** with Unreal 5.9. Epic documents [the BuildCookRun stages](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine). The optional runner’s build step in the workflow shows the exact flags.

Zip the contents of the packaged `Windows` directory. A single enclosing `Windows` folder also works. Include the launcher, `DeadWeight/Binaries/Win64/DeadWeight.exe`, engine dependencies and cooked content. Use the filename `DeadWeight-Win64.zip`. The archive must fit [GitHub's release asset limit](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases).

From the repository root in PowerShell, with GitHub CLI signed in as a maintainer and the ZIP in the current directory, the following commands stage the draft and dispatch CI. The final command authorizes publication if testing succeeds.

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$repo = 'dylnhdsn/dead-weight'
$commit = git rev-parse HEAD
if ($commit -ne (gh api "repos/$repo/commits/main" --jq .sha)) { throw 'Build the current main commit first' }
if (git status --porcelain --untracked-files=no) { throw 'Tracked files have local changes' }
$zip = (Resolve-Path -LiteralPath '.\DeadWeight-Win64.zip').Path
$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash
$tag = 'playtest-' + $commit.Substring(0, 10) + '-' + (Get-Date -Format 'yyyyMMddHHmmss')
gh release create $tag $zip --repo $repo --draft --target $commit --title "Dead Weight | $tag" --notes "Win64 Development build from $commit. SHA-256 $hash"
gh workflow run ci.yml --repo $repo --ref main -f "candidate=$tag" -f "sha256=$hash"
```

Alternatively, use **Actions → Dead Weight CI → Run workflow** on `main`. Enter the draft tag as `candidate` and the 64 hexadecimal characters of the local ZIP digest as `sha256`. A draft must target the full commit SHA and contain exactly one asset. Choose a fresh tag, without creating a Git tag beforehand. A short name such as `playtest-0.1.0` works.

The workflow verifies the draft's target against the run commit, compares the supplied hash with GitHub's asset digest and the downloaded bytes, then checks the ZIP again in the smoke job. The final job checks the current tip of `main`, tag availability, original release ID, draft status and asset digest immediately before publishing. A failed check leaves a manual candidate in draft. Correct the cause and dispatch again. If `main` advanced, build a fresh candidate. A matching digest proves which bytes ran. The maintainer remains responsible for building them from the declared source.

Drafts require push access, so the download and publication jobs receive `contents: write`. Neither checks out the project or launches the game. The smoke job has no repository token permissions. The ZIP travels between jobs as a one-day Actions artifact. People with access to workflow artifacts can download it before publication. Only stage builds suitable for public distribution. See [GitHub's release API](https://docs.github.com/en/rest/releases/releases), [CLI draft creation](https://cli.github.com/manual/gh_release_create) and [workflow artifact access](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/download-workflow-artifacts).

## Smoke test and failure diagnosis

The MSVC job also runs `Tests/FrameTests.cpp` to check UI slicing at different widths and scales. To test the pack in a standalone Development build with a graphics device, launch the game with `-DWPackTest -RenderOffscreen -unattended` and look for `DW_PACK_PASS`. This separate local check needs a viewport. It simulates normal key presses without writing to the hideout profile.

The hosted runner launches the packaged game binary directly with `-DWSmoke -nullrhi -nosound -unattended -NoSplash -NoCrashDialog` and a unique absolute log path. Success requires a fresh `DW_SMOKE_PASS` marker and exit code zero within 120 seconds. The job prints the last 40 log lines. This exercises packaged startup and the game's smoke scenario. Rendering, controller feel and network play still require separate testing.

For a failure in the combat job, run these commands in an x64 Visual Studio Developer Command Prompt at the project root.

```bat
cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /I Source\DeadWeight Tests\CombatTests.cpp Source\DeadWeight\DWSim.cpp /Fe:"%TEMP%\CombatTests.exe"
"%TEMP%\CombatTests.exe"
```

Validate workflow edits with `actionlint -config-file .github/actionlint.yaml .github/workflows/ci.yml`.

## Optional unattended cooking

Keep `UE59_RUNNER_ENABLED` unset for hosted-only testing. GitHub warns against attaching self-hosted runners to public repositories because contributors can propose workflow changes. The job condition only governs this version of the workflow. A label alone cannot isolate a machine. See [GitHub's self-hosted runner guidance](https://docs.github.com/en/actions/reference/security/secure-use#hardening-for-self-hosted-runners).

If an isolated, disposable builder is available with access restricted to this trusted workflow on `main`, give it the labels `self-hosted`, `Windows`, `X64` and `ue-5.9`. Use an up-to-date Actions runner, PowerShell 7, MSVC, the Windows SDK and a licensed Unreal 5.9 installation. Keep personal credentials and private networks off that machine. Restrict changes to `main` and review edits to workflows and build scripts. Leave the hosted path in place if these controls are unavailable.

Set the Actions repository variable `UE59_ROOT` to the directory containing `Engine`, or define the same environment variable on the builder. The repository variable wins. The fallback is `%USERPROFILE%\Epic Games\UE_5.9`. Set `UE59_RUNNER_ENABLED` to `true` to enable cooking for pushes to `main` in `dylnhdsn/dead-weight`. No PR or manual dispatch in this workflow uses the self-hosted job. Successful automatic builds create a release tagged `playtest-<run number>-<attempt>`.
