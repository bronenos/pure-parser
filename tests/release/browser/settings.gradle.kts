pluginManagement { repositories { gradlePluginPortal(); mavenCentral() } }
dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.PREFER_SETTINGS)
    repositories {
        if (providers.gradleProperty("useMavenCentral").isPresent) {
            // Resolve PureParser only from mavenCentral() below.
        } else if (providers.gradleProperty("usePublishedPackage").isPresent) {
            maven("https://maven.pkg.github.com/bronenos/pure-parser") {
                content { includeGroup("dev.bronenos") }
                credentials {
                    username = providers.gradleProperty("gpr.user").orElse(providers.environmentVariable("GPR_USER")).orNull
                    password = providers.gradleProperty("gpr.key").orElse(providers.environmentVariable("GPR_KEY")).orNull
                }
            }
        } else {
            mavenLocal { content { includeGroup("dev.bronenos") } }
        }
        mavenCentral()
        ivy("https://nodejs.org/dist") {
            patternLayout { artifact("v[revision]/[artifact]-v[revision]-[classifier].[ext]") }
            metadataSources { artifact() }; content { includeModule("org.nodejs", "node") }
        }
        ivy("https://github.com/yarnpkg/yarn/releases/download") {
            patternLayout { artifact("v[revision]/[artifact]-v[revision].[ext]") }
            metadataSources { artifact() }; content { includeModule("com.yarnpkg", "yarn") }
        }
    }
}
rootProject.name = "bridge-smoke"
