"""Build the standalone test runner for native builds outside of pio test."""

Import("env")

if "test" not in env["BUILD_TYPE"]:
    env.Replace(SRC_FILTER=["+<*>", "+<../tests/test_native/*.cpp>"])
