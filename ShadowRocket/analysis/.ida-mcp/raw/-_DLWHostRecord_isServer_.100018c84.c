// -[DLWHostRecord isServer] @ 0x100018c84
bool __cdecl -[DLWHostRecord isServer](DLWHostRecord *self, SEL a2)
{
  return (-[DLWHostRecord type](self, "type") & 0xFFFFFFCF) == 2;
}
