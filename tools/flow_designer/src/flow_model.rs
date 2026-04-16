/**
 * flow_model.rs - 流程数据模型
 *
 * 定义流程图的 JSON 数据结构，用于序列化/反序列化。
 * 流程描述文件格式示例:
 * {
 *   "flow": {
 *     "name": "door_monitor",
 *     "nodes": [...],
 *     "connections": [...],
 *     "events": [...]
 *   }
 * }
 */

use serde::{Deserialize, Serialize};
use std::collections::HashMap;

/// 流程图根结构
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlowProject {
    pub flow: Flow,
}

/// 流程定义
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Flow {
    /// 流程名称
    pub name: String,
    /// 流程版本
    #[serde(default = "default_version")]
    pub version: String,
    /// 所有节点
    pub nodes: Vec<FlowNode>,
    /// 所有连接
    pub connections: Vec<FlowConnection>,
    /// 所有事件定义
    #[serde(default)]
    pub events: Vec<FlowEvent>,
    /// 全局配置
    #[serde(default)]
    pub config: FlowConfig,
}

fn default_version() -> String {
    "1.0".to_string()
}

/// 流程节点
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlowNode {
    /// 节点唯一ID
    pub id: String,
    /// 节点类型
    #[serde(rename = "type")]
    pub node_type: NodeType,
    /// 进程名称(生成代码中的函数名)
    pub name: String,
    /// 显示名称
    #[serde(default)]
    pub display_name: String,
    /// 父节点ID (嵌套关系)
    #[serde(default)]
    pub parent: Option<String>,
    /// 节点属性
    #[serde(default)]
    pub properties: HashMap<String, String>,
    /// 画布位置
    #[serde(default)]
    pub position: Position,
    /// 输入端口
    #[serde(default)]
    pub inputs: Vec<String>,
    /// 输出端口
    #[serde(default)]
    pub outputs: Vec<String>,
}

/// 节点类型
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub enum NodeType {
    /// 进程节点
    Process,
    /// 延时节点
    Delay,
    /// 条件判断节点
    Condition,
    /// 事件等待节点
    WaitEvent,
    /// 事件发布节点
    PublishEvent,
    /// 子进程启动节点
    Spawn,
    /// 并行子进程启动节点
    SpawnParallel,
    /// 退出节点
    Exit,
    /// 循环节点
    Loop,
    /// 自定义代码节点
    CustomCode,
}

/// 画布位置
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Position {
    pub x: f64,
    pub y: f64,
}

impl Default for Position {
    fn default() -> Self {
        Position { x: 0.0, y: 0.0 }
    }
}

/// 节点间连接
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlowConnection {
    /// 连接ID
    pub id: String,
    /// 源节点ID
    pub from_node: String,
    /// 源端口名
    pub from_port: String,
    /// 目标节点ID
    pub to_node: String,
    /// 目标端口名
    pub to_port: String,
    /// 连接类型
    #[serde(default)]
    pub conn_type: ConnectionType,
}

/// 连接类型
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Default)]
pub enum ConnectionType {
    /// 顺序执行
    #[default]
    Sequence,
    /// 事件传递
    Event,
    /// 条件分支 (true)
    TrueBranch,
    /// 条件分支 (false)
    FalseBranch,
}

/// 事件定义
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlowEvent {
    /// 事件ID (数字)
    pub id: u16,
    /// 事件名称
    pub name: String,
    /// 事件数据类型
    #[serde(default)]
    pub data_type: EventDataType,
    /// 事件描述
    #[serde(default)]
    pub description: String,
}

/// 事件数据类型
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Default)]
pub enum EventDataType {
    #[default]
    None,
    I32,
    U32,
    F32,
    Ptr,
    Buf,
}

/// 流程全局配置
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FlowConfig {
    /// 最大进程数
    #[serde(default = "default_max_processes")]
    pub max_processes: u16,
    /// 最大事件数
    #[serde(default = "default_max_events")]
    pub max_events: u16,
    /// 最大订阅数
    #[serde(default = "default_max_subscriptions")]
    pub max_subscriptions: u16,
    /// 最大定时器数
    #[serde(default = "default_max_timers")]
    pub max_timers: u16,
    /// 滴答频率
    #[serde(default = "default_tick_rate")]
    pub tick_rate_hz: u32,
    /// 生成目标 (Keil/GCC/Both)
    #[serde(default = "default_target")]
    pub target: String,
}

fn default_max_processes() -> u16 { 16 }
fn default_max_events() -> u16 { 16 }
fn default_max_subscriptions() -> u16 { 32 }
fn default_max_timers() -> u16 { 8 }
fn default_tick_rate() -> u32 { 1000 }
fn default_target() -> String { "both".to_string() }

impl Default for FlowConfig {
    fn default() -> Self {
        FlowConfig {
            max_processes: default_max_processes(),
            max_events: default_max_events(),
            max_subscriptions: default_max_subscriptions(),
            max_timers: default_max_timers(),
            tick_rate_hz: default_tick_rate(),
            target: default_target(),
        }
    }
}
