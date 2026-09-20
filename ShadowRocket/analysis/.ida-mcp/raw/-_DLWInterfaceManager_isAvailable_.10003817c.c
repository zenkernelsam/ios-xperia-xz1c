// -[DLWInterfaceManager isAvailable] @ 0x10003817c
bool __cdecl -[DLWInterfaceManager isAvailable](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = -[DLWNetworkPath isSatisfied](v2, "isSatisfied");
  objc_release(v2);
  return v3;
}
