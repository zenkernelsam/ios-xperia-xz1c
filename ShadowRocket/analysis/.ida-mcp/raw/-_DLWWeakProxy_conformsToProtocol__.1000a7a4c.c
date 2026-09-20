// -[DLWWeakProxy conformsToProtocol:] @ 0x1000a7a4c
bool __cdecl -[DLWWeakProxy conformsToProtocol:](DLWWeakProxy *self, SEL a2, id a3)
{
  id v4; // x20
  id WeakRetained; // x19
  unsigned __int8 v6; // w21

  v4 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained(&self->_target);
  v6 = (unsigned __int8)objc_msgSend(WeakRetained, "conformsToProtocol:", v4);
  objc_release(v4);
  objc_release(WeakRetained);
  return v6;
}
