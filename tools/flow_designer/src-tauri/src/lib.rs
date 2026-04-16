mod codegen;
mod flow_model;

use flow_model::FlowProject;

#[tauri::command]
fn generate_code(flow_json: String, output_dir: String) -> Result<String, String> {
    let project: FlowProject = serde_json::from_str(&flow_json)
        .map_err(|e| format!("JSON error: {}", e))?;
    let gen = codegen::CodeGenerator::new(project.flow, &output_dir);
    gen.generate_all()
}

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .plugin(tauri_plugin_fs::init())
        .invoke_handler(tauri::generate_handler![generate_code])
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
