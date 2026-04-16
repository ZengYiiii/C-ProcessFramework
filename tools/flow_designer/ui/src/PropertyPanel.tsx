import { useFlowStore, NODE_TYPE_LABELS } from "./store";

/* 属性编辑面板 */
export default function PropertyPanel() {
  const selectedNodeId = useFlowStore((s) => s.selectedNodeId);
  const nodes = useFlowStore((s) => s.nodes);
  const updateNodeData = useFlowStore((s) => s.updateNodeData);
  const removeNode = useFlowStore((s) => s.removeNode);
  const addEvent = useFlowStore((s) => s.addEvent);
  const events = useFlowStore((s) => s.events);
  const removeEvent = useFlowStore((s) => s.removeEvent);

  const node = nodes.find((n) => n.id === selectedNodeId);

  if (!node) {
    return (
      <div className="panel">
        <h3>属性</h3>
        <p className="hint">点击节点查看属性</p>
        <hr />
        <EventSection events={events} addEvent={addEvent} removeEvent={removeEvent} />
      </div>
    );
  }

  const data = node.data as Record<string, unknown>;
  const props = (data.properties || {}) as Record<string, string>;
  const nodeType = String(data.nodeType || "process");

  const handleLabel = (v: string) => updateNodeData(node.id, { label: v });
  const handleType = (v: string) => updateNodeData(node.id, { nodeType: v, label: NODE_TYPE_LABELS[v] || v });
  const handleProp = (field: string, value: string) =>
    updateNodeData(node.id, { properties: { ...props, [field]: value } });

  return (
    <div className="panel">
      <h3>节点属性</h3>
      <label>名称</label>
      <input value={String(data.label || "")} onChange={(e) => handleLabel(e.target.value)} />
      <label>类型</label>
      <select value={nodeType} onChange={(e) => handleType(e.target.value)}>
        {Object.entries(NODE_TYPE_LABELS).map(([k, v]) => <option key={k} value={k}>{v}</option>)}
      </select>
      <hr />
      {nodeType === "delay" && <PropField value={props.ms || "1000"} label="延时(ms)" onChange={(v) => handleProp("ms", v)} />}
      {nodeType === "condition" && <PropField value={props.condition || ""} label="条件表达式" onChange={(v) => handleProp("condition", v)} />}
      {(nodeType === "waitEvent" || nodeType === "publishEvent") && <PropField value={props.event || ""} label="事件名称" onChange={(v) => handleProp("event", v)} />}
      {(nodeType === "spawn" || nodeType === "spawnParallel") && <PropField value={props.process || ""} label="子进程函数名" onChange={(v) => handleProp("process", v)} />}
      {nodeType === "customCode" && <PropField value={props.code || ""} label="自定义代码" onChange={(v) => handleProp("code", v)} />}
      <hr />
      <EventSection events={events} addEvent={addEvent} removeEvent={removeEvent} />
      <hr />
      <button className="btn-danger" onClick={() => removeNode(node.id)}>删除节点</button>
    </div>
  );
}

function PropField({ value, label, onChange }: { value: string; label: string; onChange: (v: string) => void }) {
  return (<><label>{label}</label><input value={value} onChange={(e) => onChange(e.target.value)} /></>);
}

function EventSection({ events, addEvent, removeEvent }: {
  events: { id: number; name: string }[];
  addEvent: (e: { id: number; name: string; data_type: string; description: string }) => void;
  removeEvent: (id: number) => void;
}) {
  const handleAdd = () => {
    const maxId = events.reduce((m, e) => Math.max(m, e.id), 0);
    addEvent({ id: maxId + 1, name: `EVT_NEW_${maxId + 1}`, data_type: "None", description: "" });
  };
  return (
    <div className="event-section">
      <h4>事件定义</h4>
      {events.map((e) => (
        <div key={e.id} className="event-item">
          <span className="event-name">{e.name}</span>
          <button className="btn-xs" onClick={() => removeEvent(e.id)}>x</button>
        </div>
      ))}
      <button className="btn-small" onClick={handleAdd}>+ 添加事件</button>
    </div>
  );
}
