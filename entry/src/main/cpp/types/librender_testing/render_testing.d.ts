import resourceManager from '@ohos.resourceManager';

export const registerMgr: (resmgr : resourceManager.ResourceManager) => number;
export const start_2d: () => number;
export const start_3d: () => number;
export const stop: () => number;
export const time_up: () => number;
export const getSum: () => number;
export const getFps: () => number;