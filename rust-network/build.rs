fn main() {
    // Android consumers must record a basename, never Cargo's host build path.
    // Without SONAME the NDK linker can emit an absolute DT_NEEDED entry.
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("android") {
        println!("cargo:rustc-cdylib-link-arg=-Wl,-soname,libtcpe_java_network.so");
    }
}
