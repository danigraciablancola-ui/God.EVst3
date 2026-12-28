GOD.E - WINDOWS VST3 BUILD

1. Create a GitHub repository named GodE.
2. Upload the CONTENTS of this ZIP to the repository root (not the enclosing folder).
   The root must contain CMakeLists.txt, Source/, and .github/workflows/build.yml.
3. Commit the files to the main branch.
4. Open the repository's Actions tab.
5. Select "Build God.E VST3" and click "Run workflow" if it has not started automatically.
6. Wait for the build job to finish.
7. Open the successful run and download the "GodE-Windows-VST3" artifact.
8. Extract the artifact. Copy God.E.vst3 to:
   C:\Program Files\Common Files\VST3
9. In Ableton Live, enable VST3 system folders and rescan plugins.

If the build fails, download or copy the complete error log from the failed
"Build VST3" or "Configure God.E" step and send it back here.

Note: this workflow builds the supplied source; it does not certify audio
behavior or host compatibility. Those require testing in Ableton on Windows.
