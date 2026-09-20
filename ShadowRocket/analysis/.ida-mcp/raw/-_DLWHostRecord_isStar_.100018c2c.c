// -[DLWHostRecord isStar] @ 0x100018c2c
bool __cdecl -[DLWHostRecord isStar](DLWHostRecord *self, SEL a2)
{
  return (-[DLWHostRecord type](self, "type") >> 4) & 1;
}
