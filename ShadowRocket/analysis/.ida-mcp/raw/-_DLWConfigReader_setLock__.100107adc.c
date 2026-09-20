// -[DLWConfigReader setLock:] @ 0x100107adc
void __cdecl -[DLWConfigReader setLock:](DLWConfigReader *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_lock, a3);
}
