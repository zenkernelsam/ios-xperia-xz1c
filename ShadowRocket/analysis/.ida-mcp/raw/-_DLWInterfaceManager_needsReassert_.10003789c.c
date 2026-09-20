// -[DLWInterfaceManager needsReassert] @ 0x10003789c
bool __cdecl -[DLWInterfaceManager needsReassert](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = -[DLWNetworkPath needsReassert](v2, "needsReassert");
  objc_release(v2);
  return v3;
}
