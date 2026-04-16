import { useCallback, useRef } from "react";
import { ReactFlow, Background, Controls, type XYPosition } from "@xyflow/react";
import "@xyflow/react/dist/style.css";
import { useFlowStore, NODE_TYPE_LABELS } from "./store";
import { nodeTypes } from "./NodeTypes";

/* 流程画布 */
export default function FlowEditor() {
  const nodes = useFlowStore((s) => s.nodes);
  const edges = useFlowStore((s) => s.edges);
  const onNodesChange = useFlowStore((s) => s.onNodesChange);
  const onEdgesChange = useFlowStore((s) => s.onEdgesChange);
  const onConnect = useFlowStore((s) => s.onConnect);
  const addNode = useFlowStore((s) => s.addNode);
  const wrapper = useRef<HTMLDivElement>(null);

  const onDragOver = useCallback((e: React.DragEvent) => { e.preventDefault(); e.dataTransfer.dropEffect = "move"; }, []);
  const onDrop = useCallback((e: React.DragEvent) => {
    e.preventDefault();
    const type = e.dataTransfer.getData("application/reactflow");
    if (!type) return;
    const bounds = wrapper.current?.getBoundingClientRect();
    if (!bounds) return;
    addNode(type, { x: e.clientX - bounds.left - 100, y: e.clientY - bounds.top - 20 });
  }, [addNode]);

  return (
    <div className="flow-editor" ref={wrapper}>
      <ReactFlow nodes={nodes} edges={edges}
        onNodesChange={onNodesChange} onEdgesChange={onEdgesChange}
        onConnect={onConnect} nodeTypes={nodeTypes}
        onDragOver={onDragOver} onDrop={onDrop} fitView>
        <Background />
        <Controls />
      </ReactFlow>
    </div>
  );
}

/* 左侧节点面板 */
export function NodePalette() {
  const addNode = useFlowStore((s) => s.addNode);
  const onDragStart = (e: React.DragEvent, type: string) => {
    e.dataTransfer.setData("application/reactflow", type);
    e.dataTransfer.effectAllowed = "move";
  };
  return (
    <div className="node-palette">
      <h3>节点</h3>
      {Object.entries(NODE_TYPE_LABELS).map(([type, label]) => (
        <div key={type} className="palette-item" draggable
          onDragStart={(e) => onDragStart(e, type)}
          onClick={() => addNode(type, { x: 200 + Math.random() * 200, y: 100 + Math.random() * 200 })}>
          {label}
        </div>
      ))}
    </div>
  );
}
