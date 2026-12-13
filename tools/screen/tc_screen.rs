// Trophy Cabinet: run the launcher's addon-screen checks (check::screens and check::ui_edit, as
// addon_screens::screen_problems does in a profile build) on one built screen, with the page it was
// copied from as its stock.
use swofty_core::ui::{catalog, check};

fn main() {
    let a: Vec<String> = std::env::args().skip(1).collect();
    let built = std::fs::read(&a[0]).expect("built .ui");
    let stock = a.get(1).map(|p| std::fs::read(p).expect("stock .ui"));
    let name = std::path::Path::new(&a[0]).file_stem().unwrap().to_string_lossy().into_owned();
    let order = vec![(name.clone(), built.clone())];
    let problems = check::screens(&order, &[]).expect("screens");
    let input = check::UiInput { resource: &name, frag: "temp", data: &built, stock: stock.as_deref() };
    let report = check::ui_edit(&input, &catalog::Scenes::default(), catalog::stock(), catalog::engine()).expect("ui_edit");
    for p in &problems {
        println!("SCREEN {p}");
    }
    for h in &report.hard {
        println!("HARD {h}");
    }
    for w in &report.warnings {
        println!("WARN {w}");
    }
    println!("{} screen problem(s), {} hard, {} warning(s)", problems.len(), report.hard.len(), report.warnings.len());
    std::process::exit(if problems.is_empty() && report.hard.is_empty() { 0 } else { 1 });
}
