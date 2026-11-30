# The patched OpenJDK source tree. configure marks its root.
filegroup(
    name = "srcs",
    srcs = glob(["**"], exclude = ["BUILD.bazel", "WORKSPACE"]),
    visibility = ["//visibility:public"],
)

exports_files(["configure"])
