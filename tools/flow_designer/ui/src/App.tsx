import FlowEditor, { NodePalette } from "./FlowEditor";
import PropertyPanel from "./PropertyPanel";
import { useFlowStore } from "./store";

export default function App() {
  const exportToJson = useFlowStore((s) => s.exportToJson);
  const loadFromJson = useFlowStore((s) => s.loadFromJson);

  /* 新建 */
  const handleNew = () => {
    loadFromJson(
      JSON.stringify({ flow: { name: "untitled", nodes: [], connections: [], events: [] } })
    );
  };

  /* 打开 JSON 文件 */
  const handleOpen = () => {
    const input = document.createElement("input");
    input.type = "file";
    input.accept = ".json";
    input.onchange = async () => {
      const file = input.files?.[0];
      if (!file) return;
      const text = await file.text();
      try {
        loadFromJson(text);
      } catch (e) {
        alert("JSON 解析失败: " + e);
      }
    };
    input.click();
  };

  /* 保存 JSON */
  const handleSave = () => {
    const json = exportToJson();
    const blob = new Blob([json], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = "flow.json";
    a.click();
    URL.revokeObjectURL(url);
  };

  /* 生成代码（调用 Tauri 后端或浏览器内生成） */
  const handleGenerate = async () => {
    const json = exportToJson();
    try {
      // 尝试调用 Tauri 命令
      const { invoke } = await import("@tauri-apps/api/core");
      const result = await invoke("generate_code", {
        flowJson: json,
        outputDir: "generated_output",
      });
      alert("代码生成成功!\n" + result);
    } catch {
      // 非 Tauri 环境：仅下载 JSON
      const blob = new Blob([json], { type: "application/json" });
      const url = URL.createObjectURL(blob);
      const a = document.createElement("a");
      a.href = url;
      a.download = "flow_for_codegen.json";
      a.click();
      URL.revokeObjectURL(url);
      alert("已下载 JSON 文件。请使用 CLI 工具生成代码:\ncargo run -- generate flow_for_codegen.json -o output");
    }
  };

  return (
    <div className="app">
      {/* 工具栏 */}
      <div className="toolbar">
        <button onClick={handleNew}>新建</button>
        <button onClick={handleOpen}>打开</button>
        <button onClick={handleSave}>保存</button>
        <button onClick={handleGenerate} className="btn-primary">生成代码</button>
      </div>

      {/* 主区域 */}
      <div className="main-area">
        <NodePalette />
        <FlowEditor />
        <PropertyPanel />
      </div>

      {/* 状态栏 */}
      <StatusBar />
    </div>
  );
}

function StatusBar() {
  const nodes = useFlowStore((s) => s.nodes);
  const edges = useFlowStore((s) => s.edges);
  return (
    <div className="statusbar">
      节点: {nodes.length} | 连接: {edges.length}
    </div>
  );
}
