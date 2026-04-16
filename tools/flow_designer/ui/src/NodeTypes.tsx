import { Handle, Position } from "@xyflow/react";
import type { Node, NodeProps } from "@xyflow/react";
import { NODE_TYPE_COLORS } from "./store";
import { useFlowStore } from "./store";

/* 自定义节点数据 */
export interface PFNodeData extends Record<string, unknown> {
  label: string;
  nodeType: string;
  properties: Record<string, string>;
}

/* 自定义节点组件 */
function PFNode({ id, data, selected }: NodeProps) {
  const selectNode = useFlowStore((s) => s.selectNode);
  const d = data as PFNodeData;
  const color = (NODE_TYPE_COLORS as Record<string, string>)[d.nodeType] || "#999";

  return (
    <div
      className={`pf-node ${selected ? "selected" : ""}`}
      style={{ borderColor: color, boxShadow: selected ? `0 0 0 2px ${color}` : "none" }}
      onClick={() => selectNode(id)}
    >
      <div className="pf-node-header" style={{ background: color }}>
        {d.label}
      </div>
      <div className="pf-node-body">
        <span className="pf-node-type">{d.nodeType}</span>
        {d.properties && Object.keys(d.properties).length > 0 && (
          <div className="pf-node-props">
            {Object.entries(d.properties).slice(0, 2).map(([k, v]) => (
              <div key={k} className="pf-prop-line">
                {k}: {String(v)}
              </div>
            ))}
          </div>
        )}
      </div>
      <Handle type="target" position={Position.Left} className="pf-handle" />
      <Handle type="source" position={Position.Right} className="pf-handle" />
    </div>
  );
}

export const nodeTypes = { pfNode: PFNode };
