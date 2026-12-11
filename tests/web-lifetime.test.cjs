const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { resolve } = require('node:path');
const { test } = require('node:test');
const { runInNewContext } = require('node:vm');

const bridgeSource = readFileSync(resolve(__dirname,
  '../PureParser/src/webMain/resources/pure_parser_bridge.js'), 'utf8');

async function setup({ registration = true, failAllocation = false, failInit = false } = {}) {
  const pointer = 4;
  const destroyed = [];
  const freed = [];
  const records = [];
  const active = new Map();
  let cleanup;
  let nextPointer = 8;
  const fields = new Map();
  const engine = {
    _malloc: size => size === 4 ? (failAllocation ? 0 : pointer) : nextPointer++,
    _free: ptr => freed.push(ptr),
    lengthBytesUTF8: () => 0,
    stringToUTF8() {},
    setValue: (address, value) => fields.set(address, value),
    getValue: address => fields.get(address),
    _pure_parser_init(ptr) {
      assert.equal(ptr, pointer);
      if (failInit) throw new Error('engine init failed');
    },
    _pure_parser_destroy: ptr => destroyed.push(ptr),
    _pure_parser_reset: ptr => assert.equal(ptr, pointer),
  };
  const context = {
    require: () => () => engine,
    FinalizationRegistry: registration ? class {
      constructor(callback) { cleanup = callback; }
      register(target, held, token) {
        records.push({ held, token });
        active.set(token, new WeakRef(target));
      }
      unregister(token) { return active.delete(token); }
    } : undefined,
  };
  runInNewContext(bridgeSource, context);
  await context.pureParserBridgePreload();
  return {
    create: () => context.webCreateParser('&', '[', ']', '##', ':', ''),
    destroy: context.webDestroyParser,
    reset: context.webReset,
    finalize: record => cleanup(record.held),
    records, active, destroyed, freed, pointer,
  };
}

test('callback and explicit destruction release each resource once, even after pointer reuse', async () => {
  const { create, destroy, reset, finalize, records, active, destroyed, freed, pointer } = await setup();
  const first = create();
  const [old] = records;
  assert.equal(active.get(old.token).deref(), first);
  // Neither the held value nor the unregister token can reach the target.
  assert.equal(old.held, old.token);
  assert.deepEqual(Reflect.ownKeys(old.held), ['parserPtr']);
  assert.equal(old.held.parserPtr, pointer);

  destroy(first);
  destroy(first);
  assert.equal(active.has(old.token), false);

  const second = create(); // The fake engine deliberately returns the same address.
  const current = records[1];
  assert.notEqual(current.held, old.held);
  finalize(old);
  reset(second);
  assert.deepEqual(destroyed, [pointer]);

  finalize(current);
  finalize(current);
  destroy(second);
  assert.equal(active.size, 0);
  assert.deepEqual(destroyed, [pointer, pointer]);
  assert.equal(freed.filter(ptr => ptr === pointer).length, 2);
});

test('failed allocations and initialization never register an owner', async () => {
  for (const options of [{ failAllocation: true }, { failInit: true }]) {
    const { create, records, destroyed, freed, pointer } = await setup(options);
    assert.throws(create, /initialize PureParser web handle|engine init failed/);
    assert.equal(records.length, 0);
    assert.deepEqual(destroyed, []);
    assert.equal(freed.includes(pointer), !!options.failInit);
  }
});

test('without FinalizationRegistry the bridge still works and internal release is idempotent', async () => {
  const { create, reset, destroy, records, destroyed, pointer } = await setup({ registration: false });
  const owner = create();
  reset(owner);
  destroy(owner);
  destroy(owner);
  assert.equal(records.length, 0);
  assert.deepEqual(destroyed, [pointer]);
});
