// -[DLWWeakProxy description] @ 0x1000a7ab8
id __cdecl -[DLWWeakProxy description](DLWWeakProxy *self, SEL a2)
{
  id WeakRetained; // x19
  void *v3; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(WeakRetained, "description"));
  objc_release(WeakRetained);
  return objc_autoreleaseReturnValue(v3);
}
