/// codegen.rs - C代码生成器
///
/// 从流程JSON描述生成C源代码、头文件和Keil工程文件。

use crate::flow_model::*;
use std::fs;
use std::path::Path;

/// 用户事件ID起始值
const PF_EVENT_USER_START: u16 = 64;

/// 代码生成器
pub struct CodeGenerator {
    flow: Flow,
    output_dir: String,
}

impl CodeGenerator {
    pub fn new(flow: Flow, output_dir: &str) -> Self {
        CodeGenerator {
            flow,
            output_dir: output_dir.to_string(),
        }
    }

    /// 生成所有文件，返回结果摘要信息
    pub fn generate_all(&self) -> Result<String, String> {
        fs::create_dir_all(&self.output_dir)
            .map_err(|e| format!("create dir failed: {}", e))?;

        self.generate_events_h()?;
        self.generate_processes_c()?;
        self.generate_config_h()?;
        self.generate_main_c()?;

        if self.flow.config.target == "keil" || self.flow.config.target == "both" {
            self.generate_keil_project()?;
        }
        if self.flow.config.target == "gcc" || self.flow.config.target == "both" {
            self.generate_cmake()?;
        }

        Ok(format!(
            "代码生成完成！输出目录: {}（流程: {}）",
            self.output_dir, self.flow.name
        ))
    }

    /// 生成事件定义头文件
    fn generate_events_h(&self) -> Result<(), String> {
        let mut c = String::new();
        c.push_str("/**\n");
        c.push_str(" * @file events_gen.h\n");
        c.push_str(&format!(" * @brief {} - event definitions (auto-generated)\n", self.flow.name));
        c.push_str(" */\n\n");
        c.push_str("#ifndef EVENTS_GEN_H\n#define EVENTS_GEN_H\n\n");
        c.push_str("#include \"pf.h\"\n\n");
        c.push_str("/* Event IDs */\n");

        for evt in &self.flow.events {
            let id = PF_EVENT_USER_START + evt.id;
            c.push_str(&format!("#define {}  ((pf_event_id_t){})\n", evt.name, id));
        }

        c.push_str("\n#endif /* EVENTS_GEN_H */\n");
        self.write_file("events_gen.h", &c)
    }

    /// 生成进程源文件
    fn generate_processes_c(&self) -> Result<(), String> {
        let mut c = String::new();
        c.push_str("/**\n");
        c.push_str(&format!(" * @file processes_gen.c - {} (auto-generated)\n", self.flow.name));
        c.push_str(" */\n\n");
        c.push_str("#include \"pf.h\"\n#include \"events_gen.h\"\n\n");

        let procs: Vec<&FlowNode> = self.flow.nodes.iter()
            .filter(|n| n.node_type == NodeType::Process)
            .collect();

        for node in &procs {
            c.push_str(&self.gen_process_fn(node));
            c.push('\n');
        }

        self.write_file("processes_gen.c", &c)
    }

    /// 生成单个进程函数
    fn gen_process_fn(&self, node: &FlowNode) -> String {
        let mut c = String::new();
        c.push_str(&format!(
            "/**\n * @brief {}\n * @param self\n * @return pf_rc_t\n */\n",
            node.display_name
        ));
        c.push_str(&format!("PF_PROCESS({})\n{{\n    PF_BEGIN();\n\n", node.name));

        let steps = self.get_child_sequence(&node.id);
        for step in &steps {
            match step.node_type {
                NodeType::Delay => {
                    let ms = step.properties.get("ms").map(|s| s.as_str()).unwrap_or("1000");
                    c.push_str(&format!("    PF_DELAY_MS({});\n", ms));
                }
                NodeType::Condition => {
                    let cond = step.properties.get("condition").map(|s| s.as_str()).unwrap_or("1");
                    c.push_str(&format!("    PF_WAIT_UNTIL({});\n", cond));
                }
                NodeType::WaitEvent => {
                    let evt = step.properties.get("event").cloned().unwrap_or_else(|| "EVT_TEST".to_string());
                    c.push_str("    {\n        pf_event_t evt;\n");
                    c.push_str(&format!("        PF_WAIT_EVENT({}, &evt);\n", evt));
                    c.push_str("    }\n");
                }
                NodeType::PublishEvent => {
                    let evt = step.properties.get("event").map(|s| s.as_str()).unwrap_or("EVT_TEST");
                    c.push_str(&format!("    pf_event_publish({}, NULL, 0);\n", evt));
                }
                NodeType::Spawn => {
                    let child = step.properties.get("process").map(|s| s.as_str()).unwrap_or("child");
                    c.push_str(&format!("    PF_SPAWN({}, \"{}\", NULL);\n", child, child));
                }
                NodeType::SpawnParallel => {
                    let child = step.properties.get("process").map(|s| s.as_str()).unwrap_or("child");
                    let var = format!("{}_pid", child);
                    c.push_str("    {\n");
                    c.push_str(&format!("        pf_pid_t {};\n", var));
                    c.push_str(&format!("        PF_SPAWN_PARALLEL({}, \"{}\", NULL, &{});\n", child, child, var));
                    c.push_str("    }\n");
                }
                NodeType::Exit => {
                    c.push_str("    PF_EXIT(PF_RESULT_OK);\n");
                }
                NodeType::Loop => {
                    c.push_str("    while (1) {\n        PF_YIELD();\n    }\n");
                }
                NodeType::CustomCode => {
                    let code = step.properties.get("code").map(|s| s.as_str()).unwrap_or("");
                    c.push_str(&format!("    {}\n", code));
                }
                NodeType::Process => {}
            }
        }

        let has_exit = steps.iter().any(|s| s.node_type == NodeType::Exit);
        if !has_exit {
            c.push_str("\n    PF_END();\n");
        }
        c.push_str("}\n");
        c
    }

    /// 获取子步骤序列
    fn get_child_sequence(&self, parent_id: &str) -> Vec<FlowNode> {
        let mut conns: Vec<&FlowConnection> = self.flow.connections.iter()
            .filter(|c| c.from_node == parent_id)
            .collect();
        conns.sort_by(|a, b| a.from_port.cmp(&b.from_port));

        let mut result = Vec::new();
        for conn in conns {
            if let Some(t) = self.flow.nodes.iter().find(|n| n.id == conn.to_node) {
                result.push(t.clone());
            }
        }
        result
    }

    /// 生成配置头文件
    fn generate_config_h(&self) -> Result<(), String> {
        let mut c = String::new();
        c.push_str(&format!(
            "/**\n * @file pf_config_gen.h - {} config (auto-generated)\n */\n\n",
            self.flow.name
        ));
        c.push_str("#ifndef PF_CONFIG_GEN_H\n#define PF_CONFIG_GEN_H\n\n");
        c.push_str("#include \"pf_config.h\"\n\n");
        c.push_str(&format!("#define GEN_MAX_PROCESSES     {}\n", self.flow.config.max_processes));
        c.push_str(&format!("#define GEN_MAX_EVENTS        {}\n", self.flow.config.max_events));
        c.push_str(&format!("#define GEN_MAX_SUBSCRIPTIONS {}\n", self.flow.config.max_subscriptions));
        c.push_str(&format!("#define GEN_MAX_TIMERS        {}\n", self.flow.config.max_timers));
        c.push_str(&format!("#define GEN_TICK_RATE_HZ      {}\n", self.flow.config.tick_rate_hz));
        c.push_str("\n#define GEN_POOL_BUF_SIZE  PF_TOTAL_BUF_SIZE( \\\n");
        c.push_str("    GEN_MAX_PROCESSES, GEN_MAX_EVENTS, \\\n");
        c.push_str("    GEN_MAX_SUBSCRIPTIONS, GEN_MAX_TIMERS)\n\n");
        c.push_str("#endif /* PF_CONFIG_GEN_H */\n");
        self.write_file("pf_config_gen.h", &c)
    }

    /// 生成主函数文件
    fn generate_main_c(&self) -> Result<(), String> {
        let mut c = String::new();
        c.push_str(&format!(
            "/**\n * @file main_gen.c - {} entry (auto-generated)\n */\n\n",
            self.flow.name
        ));
        c.push_str("#include \"pf.h\"\n#include \"events_gen.h\"\n");
        c.push_str("#include \"pf_config_gen.h\"\n\n");
        c.push_str("static uint8_t g_pool_buf[GEN_POOL_BUF_SIZE];\n\n");
        c.push_str("int main(void)\n{\n");
        c.push_str("    pf_config_t config = {\n");
        c.push_str("        .max_processes     = GEN_MAX_PROCESSES,\n");
        c.push_str("        .max_events        = GEN_MAX_EVENTS,\n");
        c.push_str("        .max_subscriptions = GEN_MAX_SUBSCRIPTIONS,\n");
        c.push_str("        .max_timers        = GEN_MAX_TIMERS,\n");
        c.push_str("        .tick_rate_hz      = GEN_TICK_RATE_HZ,\n");
        c.push_str("        .process_buf       = g_pool_buf,\n");
        c.push_str("        .process_buf_size  = sizeof(g_pool_buf),\n");
        c.push_str("    };\n\n");
        c.push_str("    pf_init(&config);\n\n");

        let roots: Vec<&FlowNode> = self.flow.nodes.iter()
            .filter(|n| n.node_type == NodeType::Process && n.parent.is_none())
            .collect();

        for node in &roots {
            c.push_str(&format!(
                "    {{ pf_pid_t p = pf_process_create({}, \"{}\", PF_PID_ROOT, NULL); pf_process_start(p); }}\n\n",
                node.name, node.name
            ));
        }

        c.push_str("    pf_run();\n    return 0;\n}\n");
        self.write_file("main_gen.c", &c)
    }

    /// 生成 Keil 工程文件
    fn generate_keil_project(&self) -> Result<(), String> {
        let name = &self.flow.name;
        let c = format!(r#"<?xml version="1.0" encoding="UTF-8"?>
<!-- ProcessFramework - {} -->
<Project>
  <Target name="{}">
    <SourceFiles>
      <File>main_gen.c</File>
      <File>processes_gen.c</File>
      <File>../../core/pf_mem.c</File>
      <File>../../core/pf_process.c</File>
      <File>../../core/pf_scheduler.c</File>
      <File>../../core/pf_event.c</File>
      <File>../../core/pf_param.c</File>
      <File>../../core/pf_timer.c</File>
      <File>../../platform/pf_port_baremetal.c</File>
    </SourceFiles>
    <IncludePaths>
      <Path>../../core</Path>
      <Path>../../platform</Path>
    </IncludePaths>
  </Target>
</Project>
"#, name, name);
        self.write_file(&format!("{}.uvprojx", name), &c)
    }

    /// 生成 CMakeLists.txt
    fn generate_cmake(&self) -> Result<(), String> {
        let name = &self.flow.name;
        let c = format!(r#"cmake_minimum_required(VERSION 3.15)
project({} C)
set(CMAKE_C_STANDARD 99)
set(PF_ROOT "${{CMAKE_CURRENT_SOURCE_DIR}}/../..")
include_directories(${{PF_ROOT}}/core ${{PF_ROOT}}/platform ${{CMAKE_CURRENT_SOURCE_DIR}})
add_executable(${{PROJECT_NAME}}
    main_gen.c processes_gen.c
    ${{PF_ROOT}}/core/pf_mem.c
    ${{PF_ROOT}}/core/pf_process.c
    ${{PF_ROOT}}/core/pf_scheduler.c
    ${{PF_ROOT}}/core/pf_event.c
    ${{PF_ROOT}}/core/pf_param.c
    ${{PF_ROOT}}/core/pf_timer.c
    ${{PF_ROOT}}/platform/pf_port_baremetal.c
)
"#, name);
        self.write_file("CMakeLists.txt", &c)
    }

    /// 写文件辅助
    fn write_file(&self, name: &str, content: &str) -> Result<(), String> {
        let path = Path::new(&self.output_dir).join(name);
        fs::write(&path, content)
            .map_err(|e| format!("write {} failed: {}", name, e))
    }
}
