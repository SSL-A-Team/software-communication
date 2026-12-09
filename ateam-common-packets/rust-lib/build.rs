use std::env;
use std::path::{Path, PathBuf};

extern crate bindgen;
use bindgen::EnumVariation;

extern crate which;
use which::which;

fn is_arm_none_eabi_sysroot_valid(
    sysroot: impl AsRef<Path> + std::convert::AsRef<std::ffi::OsStr>,
) -> bool {
    let sysroot_include = Path::new(&sysroot).join("arm-none-eabi/include");
    if !sysroot_include.exists() {
        eprintln!("the sysroot does not exist, or is malformed because it does not contain the header include folder");
        return false;
    }

    let cdefs_header = Path::new(&sysroot_include).join("sys/cdefs.h");
    if !cdefs_header.exists() {
        eprintln!("the include root appears malformed because it does not contain sys/cdefs.h");
        return false;
    }

    let types_header = Path::new(&sysroot_include).join("machine/_types.h");
    if !types_header.exists() {
        eprintln!(
            "the include root appears malformed because it does not contain machine/_types.h"
        );
        return false;
    }

    true
}

fn find_gcc_arm_embedded_sysroot() -> PathBuf {
    if let Some(user_specified_root) = env::var_os("ARM_NONE_EABI_ROOT") {
        println!(
            "user specified a embedded sysroot via $ARM_NONE_EABI_ROOT={:?}",
            user_specified_root
        );
        if is_arm_none_eabi_sysroot_valid(user_specified_root.clone()) {
            println!("OK. the specified root appears valid.");
            return PathBuf::from(user_specified_root);
        } else {
            eprintln!("ERR. User specified root appears invalid.");
        }
    }

    if let Ok(located_arm_gcc_bin) = which("arm-none-eabi-gcc") {
        println!("located arm-none-eabi-gcc on the path, attempting to find the sysroot");
        // gcc-arm-none-eabi is in gcc-arm-embedded/bin/gcc-arm-none-eabi. Two parents up is the sysroot.
        let recovered_sysroot = located_arm_gcc_bin.parent().unwrap().parent().unwrap();
        if is_arm_none_eabi_sysroot_valid(recovered_sysroot) {
            println!("OK. the recovered root appears valid.");
            return recovered_sysroot.to_path_buf();
        } else {
            eprintln!("ERR. Found root appears invalid.");
        }
    } else {
        println!("arm-none-eabi-gcc not on the path.");
    }

    panic!(
        "exhausted all options to find arm-none-eabi sysroot for bindgen. 
        Ensure arm-none-eabi-gcc is on the path and fully installed, 
        or manually set $ARM_NONE_EABI_ROOT in the environment."
    );
}

fn is_embedded_feature_enabled() -> bool {
    env::var_os("CARGO_FEATURE_EMBEDDED").is_some()
}

fn create_configured_builder() -> bindgen::Builder {
    let mut bindings = bindgen::Builder::default()
        // Use core instead of std so the bindings work in no_std (embedded)
        // contexts. core is also available on std targets, so this is safe for desktop.
        .use_core()
        .ctypes_prefix("::core::ffi");

    if is_embedded_feature_enabled() {
        let mut sysroot = find_gcc_arm_embedded_sysroot();
        sysroot.push("arm-none-eabi/include/");

        bindings = bindings
            // tell clang to target the embedded triple and where to
            // include the cross toolchain's system definitions
            .clang_arg("-target")
            .clang_arg(env::var("TARGET").unwrap())
            .clang_arg(format!("-I{}", sysroot.to_str().unwrap()));
    }

    bindings = bindings
        // Tell cargo to invalidate the built crate whenever any of the
        // included header files changed.
        .parse_callbacks(Box::new(bindgen::CargoCallbacks))
        // Put enum consts in module
        .default_enum_style(EnumVariation::ModuleConsts)
        .generate_comments(true);

    bindings
}

fn main() {
    // Tell cargo to invalidate the built crate whenever the sources change
    println!("cargo:rerun-if-changed=../include/");

    let bindings = create_configured_builder()
        // The input header we would like to generate
        // bindings for.
        .header("../include/radio.h")
        .derive_default(true)
        .generate()
        // Unwrap the Result and panic on failure.
        .expect("Unable to generate bindings");

    let robot_metadata_bindings = create_configured_builder()
        // The input header we would like to generate
        // bindings for.
        .header("../include/robot_metadata.h")
        .generate()
        // Unwrap the Result and panic on failure.
        .expect("Unable to generate robot metadata bindings");

    // Write the bindings to OUT_DIR (included by src/lib.rs). Writing into the
    // shared source dir made every dependent crate with its own target dir
    // (e.g. kicker-board and control-board) see the other's regenerated
    // bindings as a source change and rebuild.
    let out_dir = env::var("OUT_DIR").unwrap();

    bindings
        .write_to_file(Path::new(&out_dir).join("bindings.rs"))
        .expect("Couldn't write Radio packet bindings!");

    robot_metadata_bindings
        .write_to_file(Path::new(&out_dir).join("metadata_bindings.rs"))
        .expect("Couldn't write robot metadata bindings!");
}
