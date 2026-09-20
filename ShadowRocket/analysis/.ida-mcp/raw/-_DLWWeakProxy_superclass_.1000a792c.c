// -[DLWWeakProxy superclass] @ 0x1000a792c
Class __cdecl -[DLWWeakProxy superclass](DLWWeakProxy *self, SEL a2)
{
  id WeakRetained; // x19
  void *v3; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(WeakRetained, "superclass"));
  objc_release(WeakRetained);
  return (Class)objc_autoreleaseReturnValue(v3);
}
