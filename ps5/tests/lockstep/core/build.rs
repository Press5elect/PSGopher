// PSGopher lockstep harness: ParaLLEl-RSP for a core tree that has the RSP's Recompiler mode
// (src/device/rsp_parallel.rs), when run-lockstep.sh names it (PSGOPHER_PARALLEL_RSP), as Gopher64's
// build.rs does for the console; the cfg psgopher_rsp_jit tells the core it is there.
fn main() {
    println!("cargo::rustc-check-cfg=cfg(psgopher_rsp_jit)");
    println!("cargo::rustc-check-cfg=cfg(psgopher)");
    println!("cargo::rerun-if-env-changed=PSGOPHER_PARALLEL_RSP");
    let Ok(dir) = std::env::var("PSGOPHER_PARALLEL_RSP") else {
        return;
    };
    if !std::path::Path::new("src/device/rsp_parallel.rs").exists() {
        return;
    }
    let dir = std::path::PathBuf::from(dir);
    println!("cargo::rerun-if-changed={}", dir.display());
    let mut lightning = cc::Build::new();
    lightning
        .include(dir.join("lightning/include"))
        .define("HAVE_MMAP", "1")
        .opt_level(2)
        .warnings(false);
    for f in ["jit_disasm.c", "jit_memory.c", "jit_names.c", "jit_note.c", "jit_print.c", "jit_size.c", "lightning.c"] {
        lightning.file(dir.join("lightning/lib").join(f));
    }
    lightning.compile("psgopher_lightning");
    let mut rsp = cc::Build::new();
    rsp.cpp(true)
        .std("c++17")
        .include(&dir)
        .include(dir.join("arch/simd/rsp"))
        .include(dir.join("lightning/include"))
        .define("PSGOPHER_INTEGRATION", None)
        .opt_level(2)
        .flag("-msse4.1")
        .warnings(false);
    // the trace build: instruction by instruction against Gopher64's interpreter (rsp_parallel.rs)
    println!("cargo::rerun-if-env-changed=PSGOPHER_RSP_TRACE");
    if std::env::var_os("PSGOPHER_RSP_TRACE").is_some() {
        rsp.define("PSGOPHER_RSP_TRACE", None);
    }
    for f in ["psgopher_rsp_jit.cpp", "rsp_jit.cpp", "jit_allocator.cpp", "rsp_disasm.cpp"] {
        rsp.file(dir.join(f));
    }
    for sub in ["rsp", "arch/simd/rsp"] {
        for entry in std::fs::read_dir(dir.join(sub)).unwrap() {
            let path = entry.unwrap().path();
            if path.extension().is_some_and(|e| e == "cpp") {
                rsp.file(path);
            }
        }
    }
    rsp.compile("psgopher_parallel_rsp");
    println!("cargo::rustc-cfg=psgopher_rsp_jit");
}
