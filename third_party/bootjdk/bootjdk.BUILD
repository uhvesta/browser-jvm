load("@rules_java//java:defs.bzl", "java_runtime")

# A Temurin JDK for the host: the boot JDK of the OpenJDK build.
java_runtime(
    name = "jdk",
    srcs = glob(["**"], exclude = ["BUILD.bazel", "WORKSPACE"]),
    visibility = ["//visibility:public"],
)
