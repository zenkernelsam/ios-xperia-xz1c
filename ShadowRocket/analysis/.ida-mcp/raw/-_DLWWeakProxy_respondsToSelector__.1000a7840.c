// -[DLWWeakProxy respondsToSelector:] @ 0x1000a7840
bool __cdecl -[DLWWeakProxy respondsToSelector:](DLWWeakProxy *self, SEL a2, SEL a3)
{
  id WeakRetained; // x20

  WeakRetained = objc_loadWeakRetained(&self->_target);
  LOBYTE(a3) = objc_opt_respondsToSelector(WeakRetained, a3);
  objc_release(WeakRetained);
  return (unsigned __int8)a3 & 1;
}
