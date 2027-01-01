// Before the first versioned cartridge all saves were schema 0. A namespace
// selects an account slot. A schema describes the bytes inside that slot.
export function nativeSchema({ saveSchema = 0 }) {
  if (!Number.isSafeInteger(saveSchema) || saveSchema < 0) throw Error('Invalid native save schema.');
  return saveSchema;
}

export function checkSave(build, saved) {
  // Older headers omit the namespace. Their storage key already scopes them.
  if (saved.saveId !== undefined && saved.saveId !== build.saveId)
    throw Error('Save belongs to a different account namespace.');
  if (nativeSchema(saved) !== nativeSchema(build))
    throw Error('Incompatible native save schema. The existing save has been kept.');
}
