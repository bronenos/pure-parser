plugins { kotlin("multiplatform") version "2.1.10" }

val patch = providers.gradleProperty("releaseVersion").getOrElse("3.0.4")
kotlin {
    js { useEsModules(); browser(); binaries.executable() }
    sourceSets {
        jsMain.dependencies { implementation("dev.bronenos:pureparser-js:$patch") }
    }
}
