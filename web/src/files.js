// Standalone builds replace asset names with local blob URLs. A static server
// may mount the regular site at any path, including a repository subdirectory.
export const resource = path => globalThis.PEARL_FILES?.[path] ?? new URL('../'+path,import.meta.url).href;
