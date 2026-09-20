// -[DLWNetworkPath isSatisfied] @ 0x100036334
bool __cdecl -[DLWNetworkPath isSatisfied](DLWNetworkPath *self, SEL a2)
{
  return -[DLWNetworkPath status](self, "status") == 1;
}
