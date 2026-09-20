// -[DLWWeakProxy isKindOfClass:] @ 0x1000a79bc
bool __cdecl -[DLWWeakProxy isKindOfClass:](DLWWeakProxy *self, SEL a2, Class a3)
{
  id WeakRetained; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  LOBYTE(a3) = objc_opt_isKindOfClass(WeakRetained, a3);
  objc_release(WeakRetained);
  return (unsigned __int8)a3 & 1;
}
