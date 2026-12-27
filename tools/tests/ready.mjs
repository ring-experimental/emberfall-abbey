export default async ({ ev, log }) => { await new Promise((r) => setTimeout(r, 500)); log('ok', await ev(() => G.mode)); };
