From the repository root, publish and test a patch without substituting a Gradle project dependency:

```sh
./gradlew :pureparser:publishJsPublicationToMavenLocal -PreleaseVersion=3.0.4
./gradlew -p tests/release/browser clean jsBrowserDistribution -PreleaseVersion=3.0.4
python3 -m http.server 8080 --directory tests/release/browser/build/dist/js/productionExecutable
```

After publication, set `GPR_USER` and `GPR_KEY` for GitHub Packages (or `gpr.user` and `gpr.key` in `~/.gradle/gradle.properties`) and rebuild with `--refresh-dependencies -PusePublishedPackage`. This disables `mavenLocal`.

Open http://localhost:8080 and check the browser console for `PASS: Задача «R&D»`. Only the application entry is loaded by the HTML. For the independent Wasm control run `./gradlew :pureparser:wasmJsBrowserTest` with Chrome available.
