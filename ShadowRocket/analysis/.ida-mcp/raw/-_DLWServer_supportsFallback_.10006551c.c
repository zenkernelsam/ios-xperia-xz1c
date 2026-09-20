// -[DLWServer supportsFallback] @ 0x10006551c
bool __cdecl -[DLWServer supportsFallback](DLWServer *self, SEL a2)
{
  int fails; // w8
  bool v4; // zf
  bool v5; // w20

  os_unfair_lock_lock(&self->_lock);
  fails = self->_fails;
  v4 = (*((_BYTE *)&self->support + 4) & 0x30) == 0 || fails == 0;
  v5 = v4;
  if ( v4 )
    *((_BYTE *)&self->support + 4) = *((_BYTE *)&self->support + 4) & 0xCF | 0x10;
  self->_fails = fails + 1;
  os_unfair_lock_unlock(&self->_lock);
  return v5;
}
