import { TfPlugin } from './TfPlugin.ts';

export default { tf: (host: SrfViz.Host) => new TfPlugin(host) };
