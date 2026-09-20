// -[DLWWeakProxy isEqual:] @ 0x1000a7888
bool __cdecl -[DLWWeakProxy isEqual:](DLWWeakProxy *self, SEL a2, id a3)
{
  id v4; // x20
  id WeakRetained; // x19
  unsigned __int8 v6; // w21

  v4 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained(&self->_target);
  v6 = (unsigned __int8)objc_msgSend(WeakRetained, "isEqual:", v4);
  objc_release(v4);
  objc_release(WeakRetained);
  return v6;
}
