// -[DLWInterfaceManager interfaceName] @ 0x10003807c
id __cdecl -[DLWInterfaceManager interfaceName](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](v2, "interfaceName"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
