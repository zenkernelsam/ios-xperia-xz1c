// -[DLWSentinel value] @ 0x100019534
int __cdecl -[DLWSentinel value](DLWSentinel *self, SEL a2)
{
  return atomic_load((unsigned int *)&self->_value);
}
