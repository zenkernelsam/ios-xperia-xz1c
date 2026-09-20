// -[DLWWeakProxy isMemberOfClass:] @ 0x1000a7a04
bool __cdecl -[DLWWeakProxy isMemberOfClass:](DLWWeakProxy *self, SEL a2, Class a3)
{
  id WeakRetained; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  LOBYTE(a3) = (unsigned __int8)objc_msgSend(WeakRetained, "isMemberOfClass:", a3);
  objc_release(WeakRetained);
  return (char)a3;
}
