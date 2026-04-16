/**
 * main.rs - 流程设计器主入口
 *
 * 当前版本为命令行代码生成器。
 * 从 JSON 流程描述文件生成 C 源代码。
 *
 * 用法:
 *   cargo run -- generate input.json -o output_dir
 *   cargo run -- example              (生成示例流程)
 *
 * 后续可集成 Tauri 2.0 实现可视化编辑器。
 */

mod codegen;
mod flow_model;

use codegen::CodeGenerator;
use flow_model::*;
use std::env;
use std::fs;
use std::process;

fn main() {
    let args: Vec<String> = env::args().collect();

    if args.len() < 2 {
        print_usage();
        return;
    }

    match args[1].as_str() {
        "generate" | "gen" => {
            if args.len() < 3 {
                eprintln!("错误: 缺少输入文件路径");
                eprintln!("用法: flow_designer generate <flow.json> -o <output_dir>");
                process::exit(1);
            }
            let input_path = &args[2];
            let output_dir = find_arg(&args, "-o").unwrap_or_else(|| "./generated".to_string());

            generate_from_file(input_path, &output_dir);
        }
        "example" | "demo" => {
            generate_example();
        }
        "help" | "-h" | "--help" => {
            print_usage();
        }
        _ => {
            eprintln!("未知命令: {}", args[1]);
            print_usage();
            process::exit(1);
        }
    }
}

/// 从 JSON 文件生成代码
fn generate_from_file(input_path: &str, output_dir: &str) {
    println!("读取流程文件: {}", input_path);

    let json_content = fs::read_to_string(input_path)
        .unwrap_or_else(|e| {
            eprintln!("错误: 无法读取文件 '{}': {}", input_path, e);
            process::exit(1);
        });

    let project: FlowProject = serde_json::from_str(&json_content)
        .unwrap_or_else(|e| {
            eprintln!("错误: JSON 解析失败: {}", e);
            process::exit(1);
        });

    println!("流程名称: {}", project.flow.name);
    println!("节点数量: {}", project.flow.nodes.len());
    println!("连接数量: {}", project.flow.connections.len());
    println!("事件数量: {}", project.flow.events.len());
    println!("输出目录: {}", output_dir);
    println!();

    let generator = CodeGenerator::new(project.flow, output_dir);

    match generator.generate_all() {
        Ok(()) => {
            println!("代码生成完成！生成的文件:");
            println!("  - events_gen.h      (事件定义)");
            println!("  - processes_gen.c   (进程实现)");
            println!("  - pf_config_gen.h   (框架配置)");
            println!("  - main_gen.c        (主入口)");
            println!("  - CMakeLists.txt    (CMake构建)");
        }
        Err(e) => {
            eprintln!("代码生成失败: {}", e);
            process::exit(1);
        }
    }
}

/// 生成示例流程
fn generate_example() {
    let example = FlowProject {
        flow: Flow {
            name: "door_monitor".to_string(),
            version: "1.0".to_string(),
            nodes: vec![
                FlowNode {
                    id: "n1".to_string(),
                    node_type: NodeType::Process,
                    name: "sensor_reader".to_string(),
                    display_name: "传感器采集".to_string(),
                    parent: None,
                    properties: vec![
                        ("period_ms".to_string(), "200".to_string()),
                    ].into_iter().collect(),
                    position: Position { x: 100.0, y: 200.0 },
                    inputs: vec![],
                    outputs: vec!["sensor_data".to_string()],
                },
                FlowNode {
                    id: "n2".to_string(),
                    node_type: NodeType::Process,
                    name: "state_detector".to_string(),
                    display_name: "状态检测".to_string(),
                    parent: None,
                    properties: Default::default(),
                    position: Position { x: 400.0, y: 200.0 },
                    inputs: vec!["sensor_data".to_string()],
                    outputs: vec!["state_changed".to_string()],
                },
            ],
            connections: vec![
                FlowConnection {
                    id: "c1".to_string(),
                    from_node: "n1".to_string(),
                    from_port: "sensor_data".to_string(),
                    to_node: "n2".to_string(),
                    to_port: "sensor_data".to_string(),
                    conn_type: ConnectionType::Event,
                },
            ],
            events: vec![
                FlowEvent {
                    id: 1,
                    name: "EVT_SENSOR_DATA".to_string(),
                    data_type: EventDataType::F32,
                    description: "传感器数据事件".to_string(),
                },
                FlowEvent {
                    id: 2,
                    name: "EVT_DOOR_STATE_CHG".to_string(),
                    data_type: EventDataType::I32,
                    description: "门状态变化事件".to_string(),
                },
            ],
            config: FlowConfig::default(),
        },
    };

    // 保存示例 JSON
    let json = serde_json::to_string_pretty(&example).unwrap();
    fs::write("example_flow.json", &json)
        .expect("写入示例文件失败");

    println!("示例流程文件已保存: example_flow.json");
    println!();

    // 生成代码
    let generator = CodeGenerator::new(example.flow, "./generated_example");
    match generator.generate_all() {
        Ok(()) => println!("示例代码已生成到 ./generated_example/"),
        Err(e) => eprintln!("生成失败: {}", e),
    }
}

/// 查找命令行参数值
fn find_arg(args: &[String], flag: &str) -> Option<String> {
    args.iter().position(|a| a == flag)
        .and_then(|i| args.get(i + 1))
        .cloned()
}

/// 打印使用说明
fn print_usage() {
    println!("ProcessFramework 流程设计器 v0.1.0");
    println!();
    println!("用法:");
    println!("  flow_designer generate <flow.json> -o <output_dir>  从JSON生成C代码");
    println!("  flow_designer example                                生成示例流程");
    println!("  flow_designer help                                   显示帮助");
    println!();
    println!("JSON流程文件格式:");
    println!("  {{ \"flow\": {{ \"name\": \"...\", \"nodes\": [...], \"connections\": [...], \"events\": [...] }} }}");
}
