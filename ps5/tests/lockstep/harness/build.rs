// PSGopher lockstep harness: with LOCKSTEP_RENDER=1 (ps5/tests/run-lockstep.sh render), the
// renderer (src/render.cpp): parallel-rdp, Granite, volk and frame generation (ps5/framegen), from
// the candidate tree (LOCKSTEP_CANDIDATE) and the repository (LOCKSTEP_ROOT).
fn main() {
    println!("cargo::rustc-check-cfg=cfg(lockstep_render)");
    println!("cargo::rerun-if-env-changed=LOCKSTEP_RENDER");
    println!("cargo::rerun-if-changed=src/render.cpp");
    if std::env::var("LOCKSTEP_RENDER").as_deref() != Ok("1") {
        return;
    }
    let root = std::env::var("LOCKSTEP_ROOT").expect("LOCKSTEP_ROOT");
    let candidate = std::env::var("LOCKSTEP_CANDIDATE").expect("LOCKSTEP_CANDIDATE");
    let rdp = format!("{candidate}/parallel-rdp/parallel-rdp-standalone");
    println!("cargo::rerun-if-changed={root}/ps5/framegen");
    cc::Build::new()
        .include(format!("{rdp}/vulkan-headers/include"))
        .file(format!("{rdp}/volk/volk.c"))
        .opt_level(2)
        .compile("lockstep_volk");
    let mut b = cc::Build::new();
    b.cpp(true).std("c++20").opt_level(2).warnings(false)
        .define("PS5_COMPUTE_FX_VOLK", None)
        .include(format!("{rdp}/parallel-rdp")).include(format!("{rdp}/vulkan")).include(format!("{rdp}/util"))
        .include(format!("{rdp}/volk")).include(format!("{rdp}/vulkan-headers/include"))
        .include(format!("{root}/ps5/framegen"))
        .include(format!("{root}/ps5/framegen/third_party/mihawkgen/include"))
        .file("src/render.cpp")
        .file(format!("{root}/ps5/framegen/ps5_compute_fx.cpp"));
    let build_rs = std::fs::read_to_string(format!("{candidate}/build.rs")).unwrap();
    let mut seen = std::collections::BTreeSet::new();
    for m in build_rs.split('"') {
        if m.starts_with("parallel-rdp/parallel-rdp-standalone/") && m.ends_with(".cpp") && !m.contains("volk") {
            seen.insert(m.to_string());
        }
    }
    for f in &seen {
        b.file(format!("{candidate}/{f}"));
    }
    b.compile("lockstep_render");
    let mihawk = format!("{root}/ps5/framegen/third_party/mihawkgen");
    let mut m = cc::Build::new();
    m.cpp(true).std("c++20").opt_level(2).warnings(false)
        .flag("-include").flag("volk.h")
        .include(format!("{rdp}/volk")).include(format!("{rdp}/vulkan-headers/include"))
        .include(format!("{mihawk}/include")).include(format!("{mihawk}/src"))
        .define("MIHAWKGEN_MODEL_PATH", Some(format!("\"{mihawk}/model/network.fgw\"").as_str()));
    for f in ["fg_common.cpp", "fg_neural.cpp", "fg_splat.cpp", "fg_vulkan.cpp"] {
        m.file(format!("{mihawk}/src/{f}"));
    }
    m.file(format!("{root}/ps5/framegen/psgopher_mihawkgen_model.cpp"));
    m.compile("lockstep_mihawkgen");
    println!("cargo::rustc-link-lib=dl");
    println!("cargo::rustc-link-lib=stdc++");
    println!("cargo::rustc-cfg=lockstep_render");
}
