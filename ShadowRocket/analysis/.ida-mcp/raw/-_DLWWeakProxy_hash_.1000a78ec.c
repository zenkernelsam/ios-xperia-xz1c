// -[DLWWeakProxy hash] @ 0x1000a78ec
unsigned __int64 __cdecl -[DLWWeakProxy hash](DLWWeakProxy *self, SEL a2)
{
  id WeakRetained; // x19
  void *v3; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  v3 = objc_msgSend(WeakRetained, "hash");
  objc_release(WeakRetained);
  return (unsigned __int64)v3;
}
