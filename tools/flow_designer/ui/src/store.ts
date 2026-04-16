import { create } from "zustand";
import {
  type Node,
  type Edge,
  type XYPosition,
  applyNodeChanges,
  applyEdgeChanges,
  type NodeChange,
  type EdgeChange,
  type Connection,
  addEdge,
} from "@xyflow/react";

/* 节点类型 */
export type PFNodeType =
  | "process" | "delay" | "condition" | "waitEvent" | "publishEvent"
  | "spawn" | "spawnParallel" | "exit" | "loop" | "customCode";

export const NODE_TYPE_LABELS: Record<string, string> = {
  process: "进程", delay: "延时", condition: "条件",
  waitEvent: "等待事件", publishEvent: "发布事件",
  spawn: "子进程(同步)", spawnParallel: "子进程(并行)",
  exit: "退出", loop: "循环", customCode: "自定义代码",
};

export const NODE_TYPE_COLORS: Record<string, string> = {
  process: "#4a90d9", delay: "#e6a23c", condition: "#67c23a",
  waitEvent: "#f56c6c", publishEvent: "#909399",
  spawn: "#9b59b6", spawnParallel: "#8e44ad",
  exit: "#e74c3c", loop: "#1abc9c", customCode: "#34495e",
};

/* 事件定义 */
export interface FlowEvent {
  id: number; name: string; data_type: string; description: string;
}

/* Store */
interface FlowStore {
  nodes: Node[];
  edges: Edge[];
  events: FlowEvent[];
  selectedNodeId: string | null;

  onNodesChange: (changes: NodeChange[]) => void;
  onEdgesChange: (changes: EdgeChange[]) => void;
  onConnect: (connection: Connection) => void;
  addNode: (type: string, position: XYPosition) => void;
  removeNode: (id: string) => void;
  updateNodeData: (id: string, data: Record<string, unknown>) => void;
  selectNode: (id: string | null) => void;

  addEvent: (evt: FlowEvent) => void;
  removeEvent: (id: number) => void;

  loadFromJson: (json: string) => void;
  exportToJson: () => string;
}

let nodeIdCounter = 1;

export const useFlowStore = create<FlowStore>((set, get) => ({
  nodes: [],
  edges: [],
  events: [],
  selectedNodeId: null,

  onNodesChange: (changes) =>
    set({ nodes: applyNodeChanges(changes, get().nodes) }),

  onEdgesChange: (changes) =>
    set({ edges: applyEdgeChanges(changes, get().edges) }),

  onConnect: (connection) =>
    set({ edges: addEdge({ ...connection, animated: true }, get().edges) }),

  addNode: (type, position) => {
    const id = `node_${nodeIdCounter++}`;
    const label = NODE_TYPE_LABELS[type] || type;
    const newNode: Node = {
      id,
      type: "pfNode",
      position,
      data: { label, nodeType: type, properties: {} },
    };
    set({ nodes: [...get().nodes, newNode] });
  },

  removeNode: (id) => set({
    nodes: get().nodes.filter((n) => n.id !== id),
    edges: get().edges.filter((e) => e.source !== id && e.target !== id),
    selectedNodeId: get().selectedNodeId === id ? null : get().selectedNodeId,
  }),

  updateNodeData: (id, data) =>
    set({ nodes: get().nodes.map((n) => n.id === id ? { ...n, data: { ...n.data, ...data } } : n) }),

  selectNode: (id) => set({ selectedNodeId: id }),

  addEvent: (evt) => set({ events: [...get().events, evt] }),
  removeEvent: (id) => set({ events: get().events.filter((e) => e.id !== id) }),

  loadFromJson: (json) => {
    const project = JSON.parse(json);
    const flow = project.flow;
    nodeIdCounter = 1;
    const nodes: Node[] = (flow.nodes || []).map((n: Record<string, unknown>) => ({
      id: n.id as string,
      type: "pfNode",
      position: { x: ((n.position || {}) as Record<string, number>).x || 0, y: ((n.position || {}) as Record<string, number>).y || 0 },
      data: {
        label: (n.display_name as string) || (n.name as string),
        nodeType: (n.type as string).charAt(0).toLowerCase() + (n.type as string).slice(1),
        properties: (n.properties as Record<string, string>) || {},
      },
    }));
    const edges: Edge[] = (flow.connections || []).map((c: Record<string, unknown>, i: number) => ({
      id: `edge_${i}`, source: c.from_node as string, target: c.to_node as string, animated: true,
    }));
    const events: FlowEvent[] = (flow.events || []).map((e: Record<string, unknown>) => ({
      id: e.id as number, name: e.name as string,
      data_type: (e.data_type as string) || "None", description: (e.description as string) || "",
    }));
    set({ nodes, edges, events, selectedNodeId: null });
  },

  exportToJson: () => {
    const { nodes, edges, events } = get();
    const project = {
      flow: {
        name: "untitled", version: "1.0",
        nodes: nodes.map((n) => {
          const d = n.data as Record<string, unknown>;
          const nt = String(d.nodeType || "process");
          return {
            id: n.id,
            type: nt.charAt(0).toUpperCase() + nt.slice(1),
            name: String(d.label || "").replace(/\s/g, "_").toLowerCase(),
            display_name: d.label, parent: null,
            properties: d.properties || {},
            position: { x: n.position.x, y: n.position.y },
            inputs: [], outputs: [],
          };
        }),
        connections: edges.map((e, i) => ({
          id: `c${i + 1}`, from_node: e.source, from_port: "out",
          to_node: e.target, to_port: "in", conn_type: "Sequence",
        })),
        events: events.map((e) => ({ id: e.id, name: e.name, data_type: e.data_type, description: e.description })),
        config: { max_processes: 16, max_events: 16, max_subscriptions: 32, max_timers: 8, tick_rate_hz: 1000, target: "both" },
      },
    };
    return JSON.stringify(project, null, 2);
  },
}));
