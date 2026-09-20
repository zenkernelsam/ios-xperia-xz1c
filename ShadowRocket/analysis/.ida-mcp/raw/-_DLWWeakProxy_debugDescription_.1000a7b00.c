// -[DLWWeakProxy debugDescription] @ 0x1000a7b00
id __cdecl -[DLWWeakProxy debugDescription](DLWWeakProxy *self, SEL a2)
{
  id WeakRetained; // x19
  void *v3; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(WeakRetained, "debugDescription"));
  objc_release(WeakRetained);
  return objc_autoreleaseReturnValue(v3);
}
