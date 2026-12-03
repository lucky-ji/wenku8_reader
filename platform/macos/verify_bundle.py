# SPDX-License-Identifier: GPL-2.0-only
"""Audit the deployed macOS bundle before its final integrity signature."""
import json
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys


def command(*vArgs):
    return subprocess.check_output(vArgs, text=True).strip()


def minimumVersion(strVersion):
    return tuple((list(map(int, strVersion.split("."))) + [0, 0])[:3])


def loadCommands(pBinary, strArch):
    strLoad = command("otool", "-arch", strArch, "-l", str(pBinary))
    vCommands = []
    for strItem in strLoad.split("\nLoad command ")[1:]:
        oCommand = re.search(r"^\s*cmd\s+(\S+)\s*$", strItem, re.M)
        if oCommand:
            vCommands.append((oCommand.group(1), strItem))
    if not vCommands:
        raise RuntimeError(f"Mach-O load commands are missing: {pBinary.name}")
    return vCommands


def commandField(strCommand, strField):
    oField = re.search(rf"^\s*{strField}\s+(.+?)(?:\s+\(offset \d+\))?$", strCommand, re.M)
    return oField.group(1).strip() if oField else ""


def deploymentTarget(vCommands, strName):
    for strKind, strCommand in vCommands:
        if strKind == "LC_BUILD_VERSION":
            if commandField(strCommand, "platform").lower() not in {"macos", "1"}:
                raise RuntimeError(f"Unexpected Mach-O platform: {strName}")
            return commandField(strCommand, "minos")
        if strKind == "LC_VERSION_MIN_MACOSX":
            return commandField(strCommand, "version")
    raise RuntimeError(f"Mach-O deployment target is missing: {strName}")


def isMachO(pFile):
    if not pFile.is_file() or pFile.is_symlink():
        return False
    with pFile.open("rb") as oFile:
        baHeader = oFile.read(4)
    return baHeader in {
        b"\xce\xfa\xed\xfe", b"\xcf\xfa\xed\xfe", b"\xfe\xed\xfa\xce", b"\xfe\xed\xfa\xcf",
        b"\xca\xfe\xba\xbe", b"\xbe\xba\xfe\xca", b"\xca\xfe\xba\xbf", b"\xbf\xba\xfe\xca",
    }


def isSystemPath(strPath):
    return strPath.startswith(("/System/Library/", "/usr/lib/"))


def resolveRelative(strPath, pBinary, pExecutable):
    if strPath.startswith("@executable_path/"):
        return (pExecutable.parent / strPath[len("@executable_path/"):]).resolve()
    if strPath.startswith("@loader_path/"):
        return (pBinary.parent / strPath[len("@loader_path/"):]).resolve()
    return Path(strPath)


def runtimePaths(vCommands, pBinary, pExecutable, pApp):
    vPaths = []
    for strKind, strCommand in vCommands:
        if strKind != "LC_RPATH":
            continue
        strPath = commandField(strCommand, "path")
        pPath = resolveRelative(strPath, pBinary, pExecutable)
        if not pPath.is_absolute() or not (pPath.is_relative_to(pApp) or isSystemPath(str(pPath))):
            raise RuntimeError(f"External runtime search path in {pBinary.name}: {strPath}")
        vPaths.append(pPath)
    return vPaths


def auditNativeArm64(pApp, pExecutable):
    vBinaries = {}
    vMin = []
    for pFile in sorted(pApp.rglob("*")):
        if pFile.is_symlink() and not pFile.resolve().is_relative_to(pApp):
            raise RuntimeError(f"Bundle link reaches outside the app: {pFile.relative_to(pApp)}")
        if not isMachO(pFile):
            continue
        if "arm64" not in command("lipo", "-archs", str(pFile)).split():
            raise RuntimeError(f"ARM64 slice missing: {pFile.relative_to(pApp)}")
        vCommands = loadCommands(pFile, "arm64")
        vMin.append(deploymentTarget(vCommands, pFile.name))
        vBinaries[pFile] = vCommands
    vMainRPaths = runtimePaths(vBinaries[pExecutable], pExecutable, pExecutable, pApp)
    vMainLibraries = set()
    for pFile, vCommands in vBinaries.items():
        vRPaths = runtimePaths(vCommands, pFile, pExecutable, pApp) + vMainRPaths
        for strKind, strCommand in vCommands:
            if strKind not in {"LC_LOAD_DYLIB", "LC_LOAD_WEAK_DYLIB", "LC_LAZY_LOAD_DYLIB",
                               "LC_REEXPORT_DYLIB", "LC_LOAD_UPWARD_DYLIB"}:
                continue
            strLibrary = commandField(strCommand, "name")
            if pFile == pExecutable:
                vMainLibraries.add(strLibrary)
            if isSystemPath(strLibrary):
                continue
            vPaths = [(pPath / strLibrary[len("@rpath/"):]).resolve() for pPath in vRPaths] \
                if strLibrary.startswith("@rpath/") else [resolveRelative(strLibrary, pFile, pExecutable)]
            if not strLibrary.startswith("@") or not any(pPath in vBinaries for pPath in vPaths):
                raise RuntimeError(f"Unbundled dependency in {pFile.relative_to(pApp)}: {strLibrary}")
    if not any(strPath.startswith("/System/Library/Frameworks/WebKit.framework/") for strPath in vMainLibraries):
        raise RuntimeError("The ARM64 app is missing the system WebKit linkage")
    return max(vMin, key=minimumVersion), vBinaries


def brewRecord(pKeg, pProvenance, vFiles):
    strName = pKeg.parent.name
    pFormulaFiles = list((pKeg / ".brew").glob("*.rb"))
    if len(pFormulaFiles) != 1:
        raise RuntimeError(f"Missing installed Homebrew formula for {strName}")
    pFormula = pFormulaFiles[0]
    vReceipt = json.loads((pKeg / "INSTALL_RECEIPT.json").read_text(encoding="utf-8"))
    pOutput = pProvenance / strName
    pOutput.mkdir(parents=True)
    shutil.copy2(pFormula, pOutput / pFormula.name)
    strRecipe = pFormula.read_text(encoding="utf-8")
    oSourceUrl = re.search(r'^  url "([^"]+)"', strRecipe, re.M)
    oSourceSha = re.search(r'^  sha256 "([0-9a-f]{64})"', strRecipe, re.M)
    vNotices = []
    vNoticeFiles = list(pKeg.iterdir()) + list((pKeg / "share/doc").rglob("*")) + list((pKeg / "share/licenses").rglob("*"))
    for pNotice in vNoticeFiles:
        if not pNotice.name.upper().startswith(("LICEN", "COPYING", "COPYRIGHT", "NOTICE")) or not pNotice.is_file():
            continue
        if not pNotice.resolve().is_relative_to(pKeg):
            continue
        pDestination = pOutput / pNotice.relative_to(pKeg)
        pDestination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(pNotice, pDestination)
        vNotices.append(pDestination.relative_to(pProvenance).as_posix())
    return {"formula": strName, "version": pKeg.name,
            "tapGitHead": vReceipt.get("source", {}).get("tap_git_head"),
            "formulaFile": f"{strName}/{pFormula.name}",
            "sourceUrl": oSourceUrl.group(1) if oSourceUrl else None,
            "sourceSha256": oSourceSha.group(1) if oSourceSha else None,
            "bundledFiles": sorted(vFiles), "licenseFiles": sorted(vNotices)}


def recordHomebrew(pQt, pApp, vBinaries):
    pCellar = Path(command("brew", "--cellar")).resolve()
    pQtKeg = pQt.resolve()
    if pQtKeg.parent != pCellar / "qt@5":
        raise RuntimeError("The macOS ARM64 packaging kit must point to the installed Homebrew qt@5")
    pFrameworks = pApp / "Contents/Frameworks"
    vBrewKegs = {pQtKeg: sorted(pPath.name for pPath in pFrameworks.glob("Qt*.framework"))}
    for pFile, vCommands in vBinaries.items():
        if pFile.parent != pFrameworks or pFile.suffix != ".dylib":
            continue
        strUuid = next((commandField(strCommand, "uuid") for strKind, strCommand in vCommands
                        if strKind == "LC_UUID"), "")
        vCandidates = []
        for pCandidate in sorted(pCellar.glob(f"*/*/lib/{pFile.name}")):
            vSourceCommands = loadCommands(pCandidate, "arm64")
            if strUuid and any(strKind == "LC_UUID" and commandField(strCommand, "uuid") == strUuid
                               for strKind, strCommand in vSourceCommands):
                vCandidates.append(pCandidate.parent.parent)
        if len(vCandidates) != 1:
            raise RuntimeError(f"Cannot identify the Homebrew source of {pFile.name}")
        vBrewKegs.setdefault(vCandidates[0], []).append(pFile.name)
    pProvenance = pApp / "Contents/Resources/licenses/homebrew"
    return [brewRecord(pKeg, pProvenance, vBrewKegs[pKeg]) for pKeg in sorted(vBrewKegs)]


def main():
    pRoot, pQt, pApp, pOutput = (Path(strPath).resolve() for strPath in sys.argv[1:5])
    strArch = sys.argv[5]
    pInfo = pApp / "Contents/Info.plist"
    vInfo = plistlib.loads(pInfo.read_bytes())
    pExecutable = pApp / "Contents/MacOS" / vInfo["CFBundleExecutable"]
    strQtVersion = command(str(pQt / "bin/qmake"), "-query", "QT_VERSION")
    if not strQtVersion.startswith("5.15.") or command("lipo", "-archs", str(pExecutable)) != strArch:
        raise RuntimeError("Unexpected Qt version or macOS application architecture")
    vFrameworks = sorted(pPath.name for pPath in (pApp / "Contents/Frameworks").glob("*.framework"))
    if "QtTextToSpeech.framework" not in vFrameworks or not list((pApp / "Contents/PlugIns/texttospeech").glob("*.dylib")):
        raise RuntimeError("Qt TextToSpeech framework or system speech plugin missing")
    vHelpers = [pPath for pPath in pApp.rglob("QtWebEngineProcess") if pPath.is_file()]
    vMetadata = {"version": vInfo["CFBundleShortVersionString"], "platform": "macos", "architecture": strArch,
                 "commit": command("git", "-C", str(pRoot), "rev-parse", "HEAD"),
                 "tree": command("git", "-C", str(pRoot), "rev-parse", "HEAD^{tree}"),
                 "qtVersion": strQtVersion, "curlTlsBackend": "Apple SecureTransport",
                 "bundledQtFrameworks": vFrameworks,
                 "webEngineHelperArchitectures": [command("lipo", "-archs", str(pPath)) for pPath in vHelpers]}
    if strArch == "arm64":
        if vHelpers or any(strName.startswith("QtWebEngine") for strName in vFrameworks):
            raise RuntimeError("Unexpected Qt WebEngine runtime in the native WKWebView bundle")
        strMin, vBinaries = auditNativeArm64(pApp, pExecutable)
        vInfo["LSMinimumSystemVersion"] = strMin
        pInfo.write_bytes(plistlib.dumps(vInfo))
        vMetadata["webViewBackend"] = "WKWebView"
        vMetadata["qtDistribution"] = "Homebrew qt@5"
        vMetadata["homebrewDependencies"] = recordHomebrew(pQt, pApp, vBinaries)
    else:
        if not vHelpers or any(strArch not in strValue.split() for strValue in vMetadata["webEngineHelperArchitectures"]):
            raise RuntimeError("Qt WebEngine helper for Intel is missing")
        strMin = deploymentTarget(loadCommands(pExecutable, "x86_64"), pExecutable.name)
        if minimumVersion(strMin) > (10, 15, 0):
            raise RuntimeError("Unexpected minimum macOS deployment target for Intel")
        vMetadata["webViewBackend"] = "Qt WebEngine"
    vMetadata["minimumMacOs"] = strMin
    strMetadata = json.dumps(vMetadata, indent=2) + "\n"
    (pApp / "Contents/Resources/BUILD-METADATA.json").write_text(strMetadata, encoding="utf-8")
    (pOutput / "BUILD-METADATA.json").write_text(strMetadata, encoding="utf-8")


if __name__ == "__main__":
    main()
